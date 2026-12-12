#include "engine/audio/adaptive_music.hpp"

#include <algorithm>
#include <cmath>

namespace engine::audio {
namespace {
constexpr std::size_t index(Stem stem) noexcept { return static_cast<std::size_t>(stem); }
}

AdaptiveMusicDirector::AdaptiveMusicDirector(double sample_rate, double beats_per_bar) noexcept {
    (void)set_sample_rate(sample_rate);
    (void)set_beats_per_bar(beats_per_bar);
    calculate_targets();
    frame_.stem_gains = targets_;
}

bool AdaptiveMusicDirector::set_sample_rate(double sample_rate) noexcept {
    if (!std::isfinite(sample_rate) || sample_rate < 8000.0 || sample_rate > 384000.0)
        return false;
    sample_rate_ = sample_rate;
    return true;
}

bool AdaptiveMusicDirector::set_tempo(double bpm) noexcept {
    if (!std::isfinite(bpm) || bpm < 30.0 || bpm > 240.0) return false;
    parameters_.tempo_bpm = bpm;
    return true;
}

bool AdaptiveMusicDirector::set_beats_per_bar(double beats) noexcept {
    if (!std::isfinite(beats) || beats < 1.0 || beats > 16.0) return false;
    beats_per_bar_ = beats;
    return true;
}

void AdaptiveMusicDirector::set_context(const MusicContext& context) noexcept {
    const bool changed = context.state != context_.state;
    context_ = context;
    if (changed) {
        ++transition_id_;
        elapsed_transition_ = 0.0;
        calculate_targets();
    }
}

void AdaptiveMusicDirector::set_parameters(const MusicParameters& parameters) noexcept {
    parameters_ = parameters;
    parameters_.tempo_bpm = std::clamp(parameters_.tempo_bpm, 30.0, 240.0);
    parameters_.swing = unit(parameters_.swing);
    parameters_.transition_seconds = std::clamp(parameters_.transition_seconds, 0.0, 30.0);
    parameters_.variation = unit(parameters_.variation);
    parameters_.reverb_send = unit(parameters_.reverb_send);
    parameters_.percussion = unit(parameters_.percussion);
    parameters_.bass = unit(parameters_.bass);
    parameters_.melody = unit(parameters_.melody);
    parameters_.texture = unit(parameters_.texture);
    calculate_targets();
}

double AdaptiveMusicDirector::unit(double value) noexcept {
    return std::isfinite(value) ? std::clamp(value, 0.0, 1.0) : 0.0;
}

void AdaptiveMusicDirector::calculate_targets() noexcept {
    const double danger = unit(context_.danger);
    const double density = unit(context_.enemy_density);
    const double discovery = unit(context_.discovery);
    const double weather = unit(context_.weather);
    const double health_danger = 1.0 - unit(context_.player_health);
    double intensity = std::max({danger, density * 0.85, health_danger * 0.65});
    if (context_.intensity_override >= 0.0)
        intensity = unit(context_.intensity_override);
    switch (context_.state) {
        case MusicState::Menu: intensity = 0.12; break;
        case MusicState::Exploration: intensity = std::max(0.12, discovery * 0.45); break;
        case MusicState::Discovery: intensity = std::max(0.35, discovery); break;
        case MusicState::Suspense: intensity = std::max(0.55, intensity); break;
        case MusicState::Danger: intensity = std::max(0.7, intensity); break;
        case MusicState::Combat: intensity = std::max(0.75, intensity); break;
        case MusicState::EliteEncounter: intensity = std::max(0.82, intensity); break;
        case MusicState::BossIntro: intensity = 0.85; break;
        case MusicState::BossPhaseOne: intensity = std::max(0.85, intensity); break;
        case MusicState::BossPhaseTwo: intensity = 1.0; break;
        case MusicState::Victory: intensity = 0.55; break;
        case MusicState::Defeat: intensity = 0.2; break;
        case MusicState::SafeArea: intensity = 0.08; break;
        case MusicState::Credits: intensity = 0.35; break;
    }
    const double tension = unit(std::max({danger, health_danger * 0.8,
                                         context_.boss_phase * 0.9}));
    parameters_.intensity = intensity;
    parameters_.tension = tension;
    targets_[index(Stem::Ambient)] = std::clamp(0.25 + weather * 0.35 +
                                                 (1.0 - intensity) * 0.35, 0.0, 1.0);
    targets_[index(Stem::Pulse)] = std::clamp(intensity * 0.8, 0.0, 1.0);
    targets_[index(Stem::Percussion)] = std::clamp(
        std::max(parameters_.percussion, intensity * 0.95), 0.0, 1.0);
    targets_[index(Stem::Bass)] = std::clamp(
        std::max(parameters_.bass, intensity * 0.8), 0.0, 1.0);
    targets_[index(Stem::Melody)] = std::clamp(
        parameters_.melody * (0.65 + discovery * 0.35), 0.0, 1.0);
    targets_[index(Stem::Texture)] = std::clamp(
        std::max(parameters_.texture, weather * 0.7 + (1.0 - intensity) * 0.25), 0.0, 1.0);
    if (context_.state == MusicState::Menu || context_.state == MusicState::SafeArea) {
        targets_[index(Stem::Percussion)] *= 0.15;
        targets_[index(Stem::Pulse)] *= 0.2;
    }
    if (context_.state == MusicState::Victory) {
        targets_[index(Stem::Percussion)] *= 0.3;
        targets_[index(Stem::Melody)] = std::max(0.75, targets_[index(Stem::Melody)]);
    }
}

MusicFrame AdaptiveMusicDirector::update(double delta_seconds) noexcept {
    if (!std::isfinite(delta_seconds) || delta_seconds < 0.0) return frame_;
    beat_phase_seconds_ += delta_seconds;
    elapsed_transition_ += delta_seconds;
    const double duration = parameters_.transition_seconds;
    const double blend = duration <= 0.0 ? 1.0 : std::clamp(elapsed_transition_ / duration, 0.0, 1.0);
    const double smoothing = 1.0 - std::exp(-delta_seconds * (duration > 0.0 ? 4.0 / duration : 1000.0));
    for (std::size_t i = 0; i < targets_.size(); ++i) {
        const double delta = targets_[i] - frame_.stem_gains[i];
        frame_.stem_gains[i] += delta * std::max(smoothing, blend * 0.05);
        frame_.stem_gains[i] = std::clamp(frame_.stem_gains[i], 0.0, 1.0);
    }
    const double bar = bar_duration_seconds();
    frame_.next_bar_seconds = bar > 0.0 ? bar - std::fmod(beat_phase_seconds_, bar) : 0.0;
    frame_.state = context_.state;
    frame_.parameters = parameters_;
    frame_.transition_id = transition_id_;
    return frame_;
}

double AdaptiveMusicDirector::beat_duration_seconds() const noexcept {
    return 60.0 / parameters_.tempo_bpm;
}

double AdaptiveMusicDirector::bar_duration_seconds() const noexcept {
    return beat_duration_seconds() * beats_per_bar_;
}

std::string_view AdaptiveMusicDirector::state_name(MusicState state) noexcept {
    switch (state) {
        case MusicState::Menu: return "menu";
        case MusicState::Exploration: return "exploration";
        case MusicState::Discovery: return "discovery";
        case MusicState::Suspense: return "suspense";
        case MusicState::Danger: return "danger";
        case MusicState::Combat: return "combat";
        case MusicState::EliteEncounter: return "elite_encounter";
        case MusicState::BossIntro: return "boss_intro";
        case MusicState::BossPhaseOne: return "boss_phase_one";
        case MusicState::BossPhaseTwo: return "boss_phase_two";
        case MusicState::Victory: return "victory";
        case MusicState::Defeat: return "defeat";
        case MusicState::SafeArea: return "safe_area";
        case MusicState::Credits: return "credits";
    }
    return "unknown";
}

} // namespace engine::audio

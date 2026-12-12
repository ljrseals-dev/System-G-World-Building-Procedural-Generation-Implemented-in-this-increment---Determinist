#pragma once

#include "engine/variables/variable_registry.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace engine::audio {

enum class MusicState : std::uint8_t {
    Menu, Exploration, Discovery, Suspense, Danger, Combat,
    EliteEncounter, BossIntro, BossPhaseOne, BossPhaseTwo,
    Victory, Defeat, SafeArea, Credits
};

enum class Stem : std::uint8_t { Ambient, Pulse, Percussion, Bass, Melody, Texture, Count };

struct MusicContext {
    MusicState state{MusicState::Exploration};
    double player_health{1.0};
    double enemy_density{0.0};
    double danger{0.0};
    double discovery{0.0};
    double weather{0.0};
    double location_weight{0.0};
    double boss_phase{0.0};
    double intensity_override{-1.0};
};

struct MusicParameters {
    double intensity{0.25};
    double tension{0.0};
    double tempo_bpm{96.0};
    double swing{0.0};
    double transition_seconds{2.0};
    double variation{0.15};
    double reverb_send{0.2};
    double percussion{0.0};
    double bass{0.25};
    double melody{0.7};
    double texture{0.2};
    std::uint64_t procedural_seed{1};
};

struct MusicFrame {
    MusicState state{MusicState::Exploration};
    MusicParameters parameters{};
    std::array<double, static_cast<std::size_t>(Stem::Count)> stem_gains{};
    double next_bar_seconds{0.0};
    std::uint64_t transition_id{0};
};

class AdaptiveMusicDirector {
public:
    explicit AdaptiveMusicDirector(double sample_rate = 48000.0,
                                   double beats_per_bar = 4.0) noexcept;

    [[nodiscard]] bool set_sample_rate(double sample_rate) noexcept;
    [[nodiscard]] bool set_tempo(double bpm) noexcept;
    [[nodiscard]] bool set_beats_per_bar(double beats) noexcept;
    void set_context(const MusicContext& context) noexcept;
    void set_parameters(const MusicParameters& parameters) noexcept;
    [[nodiscard]] MusicFrame update(double delta_seconds) noexcept;
    [[nodiscard]] const MusicFrame& current_frame() const noexcept { return frame_; }
    [[nodiscard]] double beat_duration_seconds() const noexcept;
    [[nodiscard]] double bar_duration_seconds() const noexcept;
    [[nodiscard]] static std::string_view state_name(MusicState state) noexcept;

private:
    [[nodiscard]] static double unit(double value) noexcept;
    void calculate_targets() noexcept;

    double sample_rate_{48000.0};
    double beats_per_bar_{4.0};
    double beat_phase_seconds_{0.0};
    double elapsed_transition_{0.0};
    MusicContext context_{};
    MusicParameters parameters_{};
    MusicFrame frame_{};
    std::array<double, static_cast<std::size_t>(Stem::Count)> targets_{};
    std::uint64_t transition_id_{0};
};

} // namespace engine::audio

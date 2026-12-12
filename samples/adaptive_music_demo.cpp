#include "engine/audio/adaptive_music.hpp"
#include "engine/variables/variable_registry.hpp"

#include <iomanip>
#include <iostream>

int main() {
    engine::variables::Registry variables;
    for (auto definition : engine::variables::make_gameplay_defaults())
        if (!variables.define(std::move(definition))) return 1;

    engine::audio::AdaptiveMusicDirector director;
    const engine::audio::MusicState states[] = {
        engine::audio::MusicState::Exploration,
        engine::audio::MusicState::Discovery,
        engine::audio::MusicState::Danger,
        engine::audio::MusicState::Combat,
        engine::audio::MusicState::BossPhaseTwo,
        engine::audio::MusicState::Victory
    };
    std::cout << "Adaptive music arrangement preview (target gains, not rendered audio)\n";
    for (const auto state : states) {
        engine::audio::MusicContext context;
        context.state = state;
        context.enemy_density = state == engine::audio::MusicState::Combat ? 0.85 : 0.0;
        context.danger = state == engine::audio::MusicState::Danger ||
                         state == engine::audio::MusicState::Combat ? 0.8 : 0.0;
        context.discovery = state == engine::audio::MusicState::Discovery ? 0.9 : 0.1;
        context.boss_phase = state == engine::audio::MusicState::BossPhaseTwo ? 1.0 : 0.0;
        director.set_context(context);
        const auto frame = director.update(0.5);
        std::cout << std::left << std::setw(18)
                  << engine::audio::AdaptiveMusicDirector::state_name(state)
                  << " intensity=" << std::fixed << std::setprecision(2)
                  << frame.parameters.intensity << " percussion="
                  << frame.stem_gains[static_cast<std::size_t>(engine::audio::Stem::Percussion)]
                  << " bass="
                  << frame.stem_gains[static_cast<std::size_t>(engine::audio::Stem::Bass)]
                  << " melody="
                  << frame.stem_gains[static_cast<std::size_t>(engine::audio::Stem::Melody)]
                  << " next_bar=" << frame.next_bar_seconds << "s\n";
    }
    return 0;
}

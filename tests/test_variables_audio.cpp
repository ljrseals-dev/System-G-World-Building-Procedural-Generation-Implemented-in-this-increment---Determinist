#include "engine/audio/adaptive_music.hpp"
#include "engine/variables/variable_registry.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    using namespace engine::variables;
    Registry registry;
    for (auto definition : make_gameplay_defaults()) assert(registry.define(std::move(definition)));
    assert(registry.size() >= 25);
    assert(registry.set("player.walk_speed", 4.25) == SetResult::Applied);
    assert(registry.set("player.walk_speed", 100.0) == SetResult::OutOfRange);
    assert(registry.set("player.walk_speed", true) == SetResult::TypeMismatch);
    assert(registry.set("does.not.exist", 1.0) == SetResult::UnknownVariable);
    assert(registry.set("debug.draw_physics", true) == SetResult::Applied);
    const auto snap = registry.snapshot();
    assert(snap->find("player.walk_speed") != nullptr);
    assert(std::get<double>(snap->find("player.walk_speed")->value) == 4.25);
    assert(registry.reset("player.walk_speed"));
    assert(std::get<double>(registry.get("player.walk_speed")->value) == 3.5);

    int changes = 0;
    registry.set_change_callback([&](const Entry&, const Value&) { ++changes; });
    assert(registry.set("music.intensity", 0.8) == SetResult::Applied);
    assert(changes == 1);

    engine::audio::AdaptiveMusicDirector music;
    assert(std::abs(music.beat_duration_seconds() - 0.625) < 1.0e-9);
    assert(std::abs(music.bar_duration_seconds() - 2.5) < 1.0e-9);
    engine::audio::MusicContext exploration;
    exploration.state = engine::audio::MusicState::Exploration;
    exploration.discovery = 0.2;
    music.set_context(exploration);
    const auto calm = music.update(0.1);
    engine::audio::MusicContext combat;
    combat.state = engine::audio::MusicState::Combat;
    combat.enemy_density = 0.9;
    combat.danger = 0.8;
    music.set_context(combat);
    const auto first = music.update(0.1);
    const auto second = music.update(0.5);
    assert(first.transition_id > calm.transition_id);
    assert(second.parameters.intensity >= 0.75);
    assert(second.stem_gains[static_cast<std::size_t>(engine::audio::Stem::Percussion)] >
           calm.stem_gains[static_cast<std::size_t>(engine::audio::Stem::Percussion)]);
    assert(music.set_tempo(240.0));
    assert(!music.set_tempo(500.0));
    assert(music.update(-1.0).transition_id == second.transition_id);
    assert(engine::audio::AdaptiveMusicDirector::state_name(
        engine::audio::MusicState::BossPhaseTwo) == "boss_phase_two");

    std::cout << "Variable and adaptive music tests passed.\n";
}

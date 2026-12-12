#include "engine/world/world.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>

int main() {
    using namespace engine::world;
    TerrainConfig config{};
    config.seed = 90210;
    config.resolution = 17;
    TerrainGenerator a(config), b(config);
    const auto p = a.sample(123.25F, -87.5F);
    const auto q = b.sample(123.25F, -87.5F);
    assert(std::abs(p.height - q.height) < 1.0e-6F);
    assert(std::abs(p.normal.length() - 1.0F) < 1.0e-3F);
    assert(p.temperature >= 0.0F && p.temperature <= 1.0F);
    assert(p.moisture >= 0.0F && p.moisture <= 1.0F);

    auto chunk = a.generate({-2, 3});
    assert(chunk && chunk->heights.size() == 289);
    assert(std::abs(chunk->at(0, 0) - a.sample(-512.0F, 768.0F).height) < 1.0e-4F);
    bool threw = false;
    try { (void)chunk->at(17, 0); } catch (const std::out_of_range&) { threw = true; }
    assert(threw);

    const auto negative = WorldManager::world_to_chunk(-0.1F, -256.1F, 256.0F);
    assert((negative == ChunkCoord{-1, -2}));
    WorldManager manager(config);
    const auto region = manager.generate_region({0.0F, 0.0F, 0.0F}, 1);
    assert(region.size() == 9);
    assert((region.front().coordinate == ChunkCoord{-1, -1}));
    assert(manager.generate_region({}, -1).empty());

    WeatherSystem weather(42);
    weather.set_target(0.9F, 0.7F, 18.0F, 4.0F, 0.3F);
    weather.update(5.0F);
    assert(weather.state().cloudiness > 0.15F);
    assert(weather.state().precipitation > 0.0F);
    const auto elapsed = weather.state().elapsed_seconds;
    weather.update(-1.0F);
    assert(weather.state().elapsed_seconds == elapsed);

    WorldClock clock{};
    clock.advance(800.0);
    assert(clock.day == 1);
    assert(clock.time_of_day_seconds == 80.0);
    assert(clock.normalized_day() > 0.0F && clock.normalized_day() < 1.0F);

    bool invalid_config = false;
    try { auto bad = config; bad.resolution = 1; TerrainGenerator invalid(bad); (void)invalid; }
    catch (const std::invalid_argument&) { invalid_config = true; }
    assert(invalid_config);
    std::cout << "World systems tests passed\n";
}

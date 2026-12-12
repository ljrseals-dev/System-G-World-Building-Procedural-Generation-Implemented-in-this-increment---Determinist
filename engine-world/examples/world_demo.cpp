#include "engine/world/world.hpp"
#include <iostream>

int main() {
    engine::world::TerrainConfig config;
    config.seed = 20261212;
    engine::world::WorldManager world(config);
    const auto sample = world.sample(120.0F, -340.0F);
    const auto chunks = world.generate_region({120.0F, 0.0F, -340.0F}, 1);
    std::cout << "World seed: " << config.seed << "\n"
              << "Terrain height: " << sample.height << "\n"
              << "Loaded terrain chunks: " << chunks.size() << "\n";
}

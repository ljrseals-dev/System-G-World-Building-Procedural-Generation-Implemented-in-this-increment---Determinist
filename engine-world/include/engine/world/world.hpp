#pragma once

#include "engine/core/math.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace engine::world {

struct ChunkCoord {
    std::int32_t x = 0;
    std::int32_t z = 0;
    friend constexpr bool operator==(const ChunkCoord&, const ChunkCoord&) = default;
};

enum class Biome : std::uint8_t { Ocean, Beach, Grassland, Forest, Desert, Tundra, Alpine };

struct TerrainConfig {
    std::uint64_t seed = 1;
    float chunk_size = 256.0F;
    std::uint32_t resolution = 33;
    float base_height = 0.0F;
    float amplitude = 42.0F;
    float frequency = 0.004F;
    std::uint32_t octaves = 5;
    float persistence = 0.48F;
    float lacunarity = 2.0F;
    float sea_level = 0.0F;
};

struct TerrainSample {
    float height = 0.0F;
    engine::core::Vec3 normal{0.0F, 1.0F, 0.0F};
    float temperature = 0.5F;
    float moisture = 0.5F;
    Biome biome = Biome::Grassland;
};

struct TerrainChunk {
    ChunkCoord coordinate{};
    float world_size = 0.0F;
    std::uint32_t resolution = 0;
    std::vector<float> heights;
    [[nodiscard]] float at(std::uint32_t x, std::uint32_t z) const;
};

class TerrainGenerator {
public:
    explicit TerrainGenerator(TerrainConfig config = {});
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] const TerrainConfig& config() const noexcept { return config_; }
    [[nodiscard]] TerrainSample sample(float world_x, float world_z) const noexcept;
    [[nodiscard]] std::optional<TerrainChunk> generate(ChunkCoord coordinate) const;
private:
    [[nodiscard]] float noise(float x, float z, std::uint64_t salt) const noexcept;
    [[nodiscard]] float fractal(float x, float z, std::uint64_t salt) const noexcept;
    TerrainConfig config_;
};

struct WeatherState {
    float cloudiness = 0.15F;
    float precipitation = 0.0F;
    float wind_speed = 2.0F;
    float wind_direction_radians = 0.0F;
    float temperature_celsius = 18.0F;
    float fog_density = 0.0F;
    float elapsed_seconds = 0.0F;
};

class WeatherSystem {
public:
    explicit WeatherSystem(std::uint64_t seed = 1) noexcept : seed_(seed) {}
    void set_target(float cloudiness, float precipitation, float wind_speed,
                    float temperature_celsius, float fog_density) noexcept;
    void update(float delta_seconds) noexcept;
    [[nodiscard]] const WeatherState& state() const noexcept { return state_; }
private:
    std::uint64_t seed_;
    WeatherState state_{};
    WeatherState target_{};
};

struct WorldClock {
    double seconds_per_day = 1200.0;
    double time_of_day_seconds = 480.0;
    std::uint64_t day = 0;
    void advance(double real_delta_seconds) noexcept;
    [[nodiscard]] float normalized_day() const noexcept;
    [[nodiscard]] float sun_elevation_radians() const noexcept;
};

class WorldManager {
public:
    explicit WorldManager(TerrainConfig config = {});
    [[nodiscard]] std::vector<TerrainChunk> generate_region(
        engine::core::Vec3 center, std::int32_t radius) const;
    [[nodiscard]] TerrainSample sample(float world_x, float world_z) const noexcept;
    [[nodiscard]] const TerrainGenerator& terrain() const noexcept { return terrain_; }
    [[nodiscard]] static ChunkCoord world_to_chunk(float world_x, float world_z,
                                                    float chunk_size) noexcept;
private:
    TerrainGenerator terrain_;
};

} // namespace engine::world

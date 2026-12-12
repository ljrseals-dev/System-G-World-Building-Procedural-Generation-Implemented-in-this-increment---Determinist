#include "engine/world/world.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace engine::world {
namespace {
std::uint64_t mix(std::uint64_t value) noexcept {
    value += 0x9e3779b97f4a7c15ULL;
    value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}
float unit(std::uint64_t value) noexcept {
    return static_cast<float>(static_cast<std::uint32_t>(mix(value) >> 40U)) / 16777215.0F;
}
float smooth(float value) noexcept { return value * value * (3.0F - 2.0F * value); }
float lerp(float a, float b, float t) noexcept { return a + (b - a) * t; }
float clamp01(float value) noexcept { return std::clamp(value, 0.0F, 1.0F); }
}

float TerrainChunk::at(std::uint32_t x, std::uint32_t z) const {
    if (x >= resolution || z >= resolution || heights.size() !=
        static_cast<std::size_t>(resolution) * resolution) {
        throw std::out_of_range("terrain chunk sample outside generated grid");
    }
    return heights[static_cast<std::size_t>(z) * resolution + x];
}

TerrainGenerator::TerrainGenerator(TerrainConfig config) : config_(config) {
    if (!valid()) throw std::invalid_argument("invalid terrain configuration");
}

bool TerrainGenerator::valid() const noexcept {
    return std::isfinite(config_.chunk_size) && config_.chunk_size > 0.0F &&
        config_.resolution >= 2 && config_.resolution <= 1025 &&
        std::isfinite(config_.base_height) && std::isfinite(config_.amplitude) &&
        std::isfinite(config_.frequency) && config_.frequency > 0.0F &&
        config_.octaves >= 1 && config_.octaves <= 12 &&
        std::isfinite(config_.persistence) && config_.persistence > 0.0F &&
        config_.persistence <= 1.0F && std::isfinite(config_.lacunarity) &&
        config_.lacunarity >= 1.0F && std::isfinite(config_.sea_level);
}

float TerrainGenerator::noise(float x, float z, std::uint64_t salt) const noexcept {
    const auto ix = static_cast<std::int64_t>(std::floor(x));
    const auto iz = static_cast<std::int64_t>(std::floor(z));
    const float fx = smooth(x - static_cast<float>(ix));
    const float fz = smooth(z - static_cast<float>(iz));
    const auto hash = [this, salt](std::int64_t px, std::int64_t pz) {
        const auto ux = static_cast<std::uint64_t>(px);
        const auto uz = static_cast<std::uint64_t>(pz);
        return unit(config_.seed ^ salt ^ mix(ux) ^ (mix(uz) << 1U));
    };
    const float a = lerp(hash(ix, iz), hash(ix + 1, iz), fx);
    const float b = lerp(hash(ix, iz + 1), hash(ix + 1, iz + 1), fx);
    return lerp(a, b, fz) * 2.0F - 1.0F;
}

float TerrainGenerator::fractal(float x, float z, std::uint64_t salt) const noexcept {
    float frequency = config_.frequency;
    float amplitude = 1.0F;
    float total = 0.0F;
    float normalization = 0.0F;
    for (std::uint32_t octave = 0; octave < config_.octaves; ++octave) {
        total += noise(x * frequency, z * frequency, salt + octave * 0x9e3779b9ULL) * amplitude;
        normalization += amplitude;
        amplitude *= config_.persistence;
        frequency *= config_.lacunarity;
    }
    return normalization > 0.0F ? total / normalization : 0.0F;
}

TerrainSample TerrainGenerator::sample(float world_x, float world_z) const noexcept {
    TerrainSample result{};
    if (!std::isfinite(world_x) || !std::isfinite(world_z)) return result;
    const float continental = fractal(world_x, world_z, 0x434f4e54494e454eULL);
    const float detail = fractal(world_x, world_z, 0x44455441494cULL);
    const auto height_at = [this](float x, float z) noexcept {
        const float broad = fractal(x, z, 0x434f4e54494e454eULL);
        const float fine = fractal(x, z, 0x44455441494cULL);
        return config_.base_height + broad * config_.amplitude +
               fine * config_.amplitude * 0.22F;
    };
    result.height = config_.base_height + continental * config_.amplitude +
                    detail * config_.amplitude * 0.22F;
    const float northness = fractal(world_x + 17000.0F, world_z - 9000.0F, 0x54454d50ULL);
    result.temperature = clamp01(0.58F - std::abs(northness) * 0.32F -
                                 std::max(result.height, 0.0F) * 0.0018F);
    result.moisture = clamp01(0.5F + fractal(world_x, world_z, 0x4d4f495354ULL) * 0.5F);
    const float e = 1.0F;
    const float dx = height_at(world_x + e, world_z) - height_at(world_x - e, world_z);
    const float dz = height_at(world_x, world_z + e) - height_at(world_x, world_z - e);
    result.normal = engine::core::Vec3{-dx / (2.0F * e), 1.0F, -dz / (2.0F * e)}.normalized();
    if (result.height < config_.sea_level - 2.0F) result.biome = Biome::Ocean;
    else if (result.height < config_.sea_level + 2.0F) result.biome = Biome::Beach;
    else if (result.temperature < 0.2F) result.biome = Biome::Tundra;
    else if (result.height > 65.0F) result.biome = Biome::Alpine;
    else if (result.temperature > 0.65F && result.moisture < 0.28F) result.biome = Biome::Desert;
    else if (result.moisture > 0.58F) result.biome = Biome::Forest;
    else result.biome = Biome::Grassland;
    return result;
}

std::optional<TerrainChunk> TerrainGenerator::generate(ChunkCoord coordinate) const {
    TerrainChunk chunk{};
    chunk.coordinate = coordinate;
    chunk.world_size = config_.chunk_size;
    chunk.resolution = config_.resolution;
    const auto count = static_cast<std::size_t>(chunk.resolution) * chunk.resolution;
    chunk.heights.resize(count);
    const float spacing = chunk.world_size / static_cast<float>(chunk.resolution - 1);
    const double origin_x = static_cast<double>(coordinate.x) * static_cast<double>(chunk.world_size);
    const double origin_z = static_cast<double>(coordinate.z) * static_cast<double>(chunk.world_size);
    for (std::uint32_t z = 0; z < chunk.resolution; ++z) {
        for (std::uint32_t x = 0; x < chunk.resolution; ++x) {
            const float wx = static_cast<float>(origin_x + static_cast<double>(x) * static_cast<double>(spacing));
            const float wz = static_cast<float>(origin_z + static_cast<double>(z) * static_cast<double>(spacing));
            chunk.heights[static_cast<std::size_t>(z) * chunk.resolution + x] =
                sample(wx, wz).height;
        }
    }
    return chunk;
}

void WeatherSystem::set_target(float cloudiness, float precipitation, float wind_speed,
                               float temperature_celsius, float fog_density) noexcept {
    target_.cloudiness = clamp01(cloudiness);
    target_.precipitation = clamp01(precipitation);
    target_.wind_speed = std::clamp(wind_speed, 0.0F, 150.0F);
    target_.temperature_celsius = std::clamp(temperature_celsius, -100.0F, 70.0F);
    target_.fog_density = clamp01(fog_density);
}

void WeatherSystem::update(float delta_seconds) noexcept {
    if (!std::isfinite(delta_seconds) || delta_seconds <= 0.0F) return;
    const float blend = 1.0F - std::exp(-delta_seconds * 0.08F);
    state_.cloudiness = lerp(state_.cloudiness, target_.cloudiness, blend);
    state_.precipitation = lerp(state_.precipitation, target_.precipitation, blend);
    state_.wind_speed = lerp(state_.wind_speed, target_.wind_speed, blend);
    state_.temperature_celsius = lerp(state_.temperature_celsius, target_.temperature_celsius, blend);
    state_.fog_density = lerp(state_.fog_density, target_.fog_density, blend);
    state_.wind_direction_radians = std::fmod(state_.wind_direction_radians +
        delta_seconds * (0.01F + unit(seed_) * 0.015F), engine::core::kTwoPi);
    state_.elapsed_seconds += delta_seconds;
}

void WorldClock::advance(double real_delta_seconds) noexcept {
    if (!std::isfinite(real_delta_seconds) || real_delta_seconds <= 0.0 ||
        !std::isfinite(seconds_per_day) || seconds_per_day <= 0.0) return;
    const double total = time_of_day_seconds + real_delta_seconds;
    const double days = std::floor(total / seconds_per_day);
    if (days > 0.0) {
        const auto increment = static_cast<std::uint64_t>(std::min(
            days, static_cast<double>(std::numeric_limits<std::uint64_t>::max() - day)));
        day += increment;
    }
    time_of_day_seconds = std::fmod(total, seconds_per_day);
}

float WorldClock::normalized_day() const noexcept {
    if (!std::isfinite(seconds_per_day) || seconds_per_day <= 0.0) return 0.0F;
    return static_cast<float>(std::clamp(time_of_day_seconds / seconds_per_day, 0.0, 1.0));
}

float WorldClock::sun_elevation_radians() const noexcept {
    return std::sin(normalized_day() * engine::core::kTwoPi - engine::core::kHalfPi) *
           engine::core::kHalfPi;
}

WorldManager::WorldManager(TerrainConfig config) : terrain_(config) {}

ChunkCoord WorldManager::world_to_chunk(float world_x, float world_z, float chunk_size) noexcept {
    if (!std::isfinite(world_x) || !std::isfinite(world_z) ||
        !std::isfinite(chunk_size) || chunk_size <= 0.0F) return {};
    const auto x = std::floor(static_cast<double>(world_x) / static_cast<double>(chunk_size));
    const auto z = std::floor(static_cast<double>(world_z) / static_cast<double>(chunk_size));
    return {static_cast<std::int32_t>(std::clamp(x,
                static_cast<double>(std::numeric_limits<std::int32_t>::min()),
                static_cast<double>(std::numeric_limits<std::int32_t>::max()))),
            static_cast<std::int32_t>(std::clamp(z,
                static_cast<double>(std::numeric_limits<std::int32_t>::min()),
                static_cast<double>(std::numeric_limits<std::int32_t>::max())))};
}

std::vector<TerrainChunk> WorldManager::generate_region(engine::core::Vec3 center,
                                                         std::int32_t radius) const {
    std::vector<TerrainChunk> chunks;
    if (radius < 0 || radius > 32) return chunks;
    const auto center_chunk = world_to_chunk(center.x, center.z, terrain_.config().chunk_size);
    const auto side = static_cast<std::size_t>(radius * 2 + 1);
    chunks.reserve(side * side);
    for (std::int32_t z = -radius; z <= radius; ++z) {
        for (std::int32_t x = -radius; x <= radius; ++x) {
            const auto cx = static_cast<std::int64_t>(center_chunk.x) + x;
            const auto cz = static_cast<std::int64_t>(center_chunk.z) + z;
            if (cx < std::numeric_limits<std::int32_t>::min() ||
                cx > std::numeric_limits<std::int32_t>::max() ||
                cz < std::numeric_limits<std::int32_t>::min() ||
                cz > std::numeric_limits<std::int32_t>::max()) continue;
            auto chunk = terrain_.generate({static_cast<std::int32_t>(cx),
                                            static_cast<std::int32_t>(cz)});
            if (chunk) chunks.push_back(std::move(*chunk));
        }
    }
    return chunks;
}

TerrainSample WorldManager::sample(float world_x, float world_z) const noexcept {
    return terrain_.sample(world_x, world_z);
}

} // namespace engine::world

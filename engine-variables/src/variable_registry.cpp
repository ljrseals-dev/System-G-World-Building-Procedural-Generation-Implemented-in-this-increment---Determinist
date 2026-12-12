#include "engine/variables/variable_registry.hpp"

#include <algorithm>
#include <cmath>
#include <type_traits>

namespace engine::variables {

const Entry* Snapshot::find(std::string_view id) const {
    const auto it = std::find_if(entries_.begin(), entries_.end(),
        [id](const Entry& entry) { return entry.definition.id == id; });
    return it == entries_.end() ? nullptr : &*it;
}

Registry::Registry() {
    published_.store(std::make_shared<const Snapshot>(), std::memory_order_release);
}

bool Registry::same_type(const Value& lhs, const Value& rhs) noexcept {
    return lhs.index() == rhs.index();
}

namespace {
bool value_equal(const Value& lhs, const Value& rhs) {
    if (lhs.index() != rhs.index()) return false;
    return std::visit([](const auto& a, const auto& b) -> bool {
        using A = std::decay_t<decltype(a)>;
        using B = std::decay_t<decltype(b)>;
        if constexpr (!std::is_same_v<A, B>) return false;
        else if constexpr (std::is_same_v<A, core::Vec2>) return a.x == b.x && a.y == b.y;
        else if constexpr (std::is_same_v<A, core::Vec3>) return a.x == b.x && a.y == b.y && a.z == b.z;
        else if constexpr (std::is_same_v<A, core::Vec4>) return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
        else if constexpr (std::is_same_v<A, Color>) return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
        else if constexpr (std::is_same_v<A, EnumValue>) return a.value == b.value;
        else if constexpr (std::is_same_v<A, Duration>) return a.seconds == b.seconds;
        else return a == b;
    }, lhs, rhs);
}
} // namespace

bool Registry::validate_and_clamp(const Definition& definition, Value& value) noexcept {
    const auto clamp_number = [&](double input, double& output) -> bool {
        if (!std::isfinite(input)) return false;
        if (definition.range.minimum && input < *definition.range.minimum) return false;
        if (definition.range.maximum && input > *definition.range.maximum) return false;
        output = input;
        return true;
    };

    if (auto* number = std::get_if<double>(&value)) {
        double checked{};
        if (!clamp_number(*number, checked)) return false;
        *number = checked;
    } else if (auto* integer = std::get_if<std::int64_t>(&value)) {
        double checked{};
        if (!clamp_number(static_cast<double>(*integer), checked)) return false;
    } else if (auto* duration = std::get_if<Duration>(&value)) {
        double checked{};
        if (!clamp_number(duration->seconds, checked)) return false;
    }
    return true;
}

bool Registry::define(Definition definition) {
    if (definition.id.empty() || definition.category.empty()) return false;
    if (definition.range.minimum && definition.range.maximum &&
        *definition.range.minimum > *definition.range.maximum) return false;
    if (!validate_and_clamp(definition, definition.default_value)) return false;

    std::scoped_lock lock(mutex_);
    if (entries_.contains(definition.id)) return false;
    Entry entry{definition, definition.default_value, ++revision_};
    entries_.emplace(definition.id, std::move(entry));
    publish_snapshot_locked();
    return true;
}

SetResult Registry::set(std::string_view id, const Value& requested) {
    ChangeCallback callback;
    Entry changed;
    Value previous;
    {
        std::scoped_lock lock(mutex_);
        const auto it = entries_.find(std::string(id));
        if (it == entries_.end()) return SetResult::UnknownVariable;
        Entry& entry = it->second;
        if (entry.definition.access == Access::ReadOnly) return SetResult::ReadOnly;
        if (!same_type(entry.value, requested)) return SetResult::TypeMismatch;
        Value candidate = requested;
        if (!validate_and_clamp(entry.definition, candidate)) return SetResult::OutOfRange;
        if (value_equal(candidate, entry.value)) return SetResult::Unchanged;
        previous = entry.value;
        entry.value = std::move(candidate);
        entry.revision = ++revision_;
        changed = entry;
        callback = callback_;
        publish_snapshot_locked();
    }
    if (callback) callback(changed, previous);
    return SetResult::Applied;
}

std::optional<Entry> Registry::get(std::string_view id) const {
    const auto view = snapshot();
    if (const Entry* entry = view->find(id)) return *entry;
    return std::nullopt;
}

std::shared_ptr<const Snapshot> Registry::snapshot() const noexcept {
    return published_.load(std::memory_order_acquire);
}

bool Registry::reset(std::string_view id) {
    const auto current = get(id);
    if (!current) return false;
    const SetResult result = set(id, current->definition.default_value);
    return result == SetResult::Applied || result == SetResult::Unchanged;
}

std::size_t Registry::size() const {
    std::scoped_lock lock(mutex_);
    return entries_.size();
}

void Registry::set_change_callback(ChangeCallback callback) {
    std::scoped_lock lock(mutex_);
    callback_ = std::move(callback);
}

void Registry::publish_snapshot_locked() {
    auto next = std::make_shared<Snapshot>();
    next->revision_ = revision_;
    next->entries_.reserve(entries_.size());
    for (const auto& [id, entry] : entries_) {
        next->index_.emplace(id, next->entries_.size());
        next->entries_.push_back(entry);
    }
    std::sort(next->entries_.begin(), next->entries_.end(),
              [](const Entry& a, const Entry& b) { return a.definition.id < b.definition.id; });
    next->index_.clear();
    for (std::size_t i = 0; i < next->entries_.size(); ++i)
        next->index_.emplace(next->entries_[i].definition.id, i);
    published_.store(std::move(next), std::memory_order_release);
}

std::vector<Definition> make_gameplay_defaults() {
    using namespace std::string_literals;
    std::vector<Definition> result;
    const auto number = [&](std::string id, double value, double lo, double hi,
                            std::string category, std::string unit = {}) {
        result.push_back({std::move(id), value, std::move(category), {}, std::move(unit),
                          {lo, hi, 0.0}, Persistence::Profile, Access::ReadWrite});
    };
    number("player.walk_speed", 3.5, 0.0, 20.0, "player", "m/s");
    number("player.run_speed", 5.5, 0.0, 30.0, "player", "m/s");
    number("player.sprint_speed", 7.5, 0.0, 40.0, "player", "m/s");
    number("player.jump_velocity", 6.5, 0.0, 30.0, "player", "m/s");
    number("player.gravity_scale", 1.0, 0.0, 5.0, "player");
    number("player.max_health", 100.0, 1.0, 10000.0, "player", "HP");
    number("player.stamina_regen", 12.0, 0.0, 1000.0, "player", "HP/s");
    number("combat.base_damage", 18.0, 0.0, 10000.0, "combat", "HP");
    number("combat.attack_range", 2.2, 0.0, 100.0, "combat", "m");
    number("combat.attack_cooldown", 0.65, 0.0, 60.0, "combat", "s");
    number("ai.vision_range", 24.0, 0.0, 500.0, "ai", "m");
    number("ai.hearing_range", 12.0, 0.0, 500.0, "ai", "m");
    number("ai.aggression", 0.55, 0.0, 1.0, "ai");
    number("world.wind_speed", 2.0, 0.0, 200.0, "world", "m/s");
    number("world.fog_density", 0.08, 0.0, 1.0, "world");
    number("world.rain_intensity", 0.0, 0.0, 1.0, "world");
    number("camera.sensitivity", 1.0, 0.05, 5.0, "camera");
    number("difficulty.damage_scale", 1.0, 0.1, 10.0, "difficulty");
    number("music.intensity", 0.25, 0.0, 1.0, "music");
    number("music.tension", 0.0, 0.0, 1.0, "music");
    number("music.tempo", 96.0, 30.0, 240.0, "music", "BPM");
    number("music.percussion_amount", 0.0, 0.0, 1.0, "music");
    number("music.melody_amount", 0.7, 0.0, 1.0, "music");
    number("audio.master_gain", 1.0, 0.0, 2.0, "audio");
    number("audio.music_gain", 0.8, 0.0, 2.0, "audio");
    number("audio.sfx_gain", 0.9, 0.0, 2.0, "audio");
    number("player.air_control", 0.35, 0.0, 1.0, "player");
    number("player.ground_friction", 7.0, 0.0, 50.0, "player");
    number("player.stamina_max", 100.0, 1.0, 10000.0, "player");
    number("player.stamina_sprint_cost", 18.0, 0.0, 1000.0, "player");
    number("combat.critical_chance", 0.08, 0.0, 1.0, "combat");
    number("combat.critical_multiplier", 1.8, 1.0, 20.0, "combat");
    number("combat.knockback_scale", 1.0, 0.0, 20.0, "combat");
    number("ai.reaction_seconds", 0.35, 0.0, 10.0, "ai", "s");
    number("ai.patrol_speed", 1.8, 0.0, 20.0, "ai", "m/s");
    number("ai.attack_accuracy", 0.65, 0.0, 1.0, "ai");
    number("world.wind_gustiness", 0.2, 0.0, 1.0, "world");
    number("world.cloud_coverage", 0.25, 0.0, 1.0, "world");
    number("world.temperature_c", 18.0, -80.0, 65.0, "world", "C");
    number("world.time_scale", 1.0, 0.0, 100.0, "world");
    number("world.ambient_light", 0.7, 0.0, 10.0, "world");
    number("camera.follow_distance", 4.5, 0.25, 30.0, "camera", "m");
    number("camera.follow_height", 1.7, -5.0, 20.0, "camera", "m");
    number("camera.field_of_view", 70.0, 20.0, 140.0, "camera", "degrees");
    number("difficulty.enemy_health_scale", 1.0, 0.1, 20.0, "difficulty");
    number("difficulty.enemy_count_scale", 1.0, 0.0, 10.0, "difficulty");
    number("music.swing", 0.0, 0.0, 1.0, "music");
    number("music.bass_amount", 0.25, 0.0, 1.0, "music");
    number("music.texture_amount", 0.2, 0.0, 1.0, "music");
    number("music.reverb_send", 0.2, 0.0, 1.0, "music");
    number("music.transition_seconds", 2.0, 0.0, 30.0, "music", "s");
    number("music.variation", 0.15, 0.0, 1.0, "music");
    number("audio.ambience_gain", 0.8, 0.0, 2.0, "audio");
    number("audio.voice_gain", 1.0, 0.0, 2.0, "audio");
    number("audio.master_limiter_ceiling", 0.98, 0.1, 1.0, "audio");
    number("ui.scale", 1.0, 0.5, 3.0, "ui");
    number("ui.subtitle_scale", 1.0, 0.5, 3.0, "ui");
    number("performance.target_fps", 60.0, 15.0, 360.0, "performance", "FPS");
    result.push_back({"debug.draw_physics", false, "debug", {}, {}, {}, Persistence::Session});
    result.push_back({"world.location", std::string("arrival"), "world", {}, {}, {}, Persistence::SaveGame});
    return result;
}

} // namespace engine::variables

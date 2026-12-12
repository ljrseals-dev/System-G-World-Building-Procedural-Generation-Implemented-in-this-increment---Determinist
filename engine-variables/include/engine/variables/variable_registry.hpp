#pragma once

#include "engine/core/math.hpp"

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

namespace engine::variables {

struct Color { float r{1.0F}, g{1.0F}, b{1.0F}, a{1.0F}; };
struct EnumValue { std::string value; };
struct Duration { double seconds{0.0}; };

using Value = std::variant<bool, std::int64_t, double, std::string,
                           core::Vec2, core::Vec3, core::Vec4,
                           Color, EnumValue, Duration>;

enum class Persistence : std::uint8_t { Transient, Session, Profile, SaveGame };
enum class Access : std::uint8_t { ReadOnly, ReadWrite };

struct NumericRange {
    std::optional<double> minimum;
    std::optional<double> maximum;
    double step{0.0};
};

struct Definition {
    std::string id;
    Value default_value{0.0};
    std::string category;
    std::string description;
    std::string unit;
    NumericRange range{};
    Persistence persistence{Persistence::Transient};
    Access access{Access::ReadWrite};
};

struct Entry {
    Definition definition;
    Value value;
    std::uint64_t revision{0};
};

enum class SetResult : std::uint8_t {
    Applied, Unchanged, UnknownVariable, ReadOnly, TypeMismatch, OutOfRange, InvalidValue
};

class Snapshot {
public:
    [[nodiscard]] const Entry* find(std::string_view id) const;
    [[nodiscard]] std::uint64_t revision() const noexcept { return revision_; }
    [[nodiscard]] const std::vector<Entry>& entries() const noexcept { return entries_; }

private:
    friend class Registry;
    std::uint64_t revision_{0};
    std::vector<Entry> entries_;
    std::unordered_map<std::string, std::size_t> index_;
};

class Registry {
public:
    using ChangeCallback = std::function<void(const Entry&, const Value& previous)>;

    Registry();

    [[nodiscard]] bool define(Definition definition);
    [[nodiscard]] SetResult set(std::string_view id, const Value& value);
    [[nodiscard]] std::optional<Entry> get(std::string_view id) const;
    [[nodiscard]] std::shared_ptr<const Snapshot> snapshot() const noexcept;
    [[nodiscard]] bool reset(std::string_view id);
    [[nodiscard]] std::size_t size() const;
    void set_change_callback(ChangeCallback callback);

private:
    static bool same_type(const Value& lhs, const Value& rhs) noexcept;
    static bool validate_and_clamp(const Definition& definition, Value& value) noexcept;
    void publish_snapshot_locked();

    mutable std::mutex mutex_;
    std::unordered_map<std::string, Entry> entries_;
    std::uint64_t revision_{0};
    ChangeCallback callback_;
    std::atomic<std::shared_ptr<const Snapshot>> published_;
};

[[nodiscard]] std::vector<Definition> make_gameplay_defaults();

} // namespace engine::variables

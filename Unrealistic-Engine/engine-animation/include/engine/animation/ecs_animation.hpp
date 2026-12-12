#pragma once

#include "engine/ecs/registry.hpp"
#include "engine/ecs/transform.hpp"
#include "pa/spring.hpp"

#include <cmath>

namespace engine::animation {

// ECS-owned spring state. The pa::Vec3 payload is intentionally retained to
// avoid changing the original spring algorithm or its numerical behavior.
struct SpringMotion {
    pa::Spring<pa::Vec3> spring{};
    pa::Vec3 target{};
    bool write_local_position = true;
};

// Call on the Registry owning thread; Registry is not a concurrent mutation API.\n// Updates only entities carrying SpringMotion. LocalTransform is optional;
// when present and write_local_position is true, spring position is adapted
// into engine-core coordinates. Registry destruction removes this component
// through the foundation's normal generational ECS lifecycle.
inline void update_spring_motion(engine::ecs::Registry& registry, float dt) {
    if (!(dt >= 0.0F) || !std::isfinite(dt)) return;
    registry.each<SpringMotion>([&](engine::ecs::Entity entity, SpringMotion& motion) {
        motion.spring.Step(motion.target, dt);
        if (motion.write_local_position && registry.has<engine::ecs::LocalTransform>(entity)) {
            const auto& p = motion.spring.x;
            registry.get<engine::ecs::LocalTransform>(entity).position =
                engine::core::Vec3{p.x, p.y, p.z};
        }
    });
}

} // namespace engine::animation

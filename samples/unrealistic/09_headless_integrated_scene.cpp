#include "engine/animation/ecs_animation.hpp"
#include "engine/physics/physics.hpp"
#include "engine/postprocess/postprocess.hpp"
#include "engine/rhi/rhi.hpp"
#include "engine/renderer/renderer.hpp"
#include <iostream>
#include <memory>
#include <vector>
int main() {
    engine::ecs::Registry registry;
    const auto actor = registry.create();
    registry.emplace<engine::ecs::LocalTransform>(actor);
    auto& motion = registry.emplace<engine::animation::SpringMotion>(actor);
    motion.target = {0.0F, 1.0F, 0.0F};
    engine::animation::update_spring_motion(registry, 1.0F / 60.0F);
    engine::physics::RigidBody body;
    body.force = {0.0F, -9.81F, 0.0F};
    engine::physics::integrate(body, 1.0F / 60.0F);
    engine::postprocess::CpuImage image{2,2,std::vector<float>(16,0.5F)};
    engine::postprocess::CpuPostProcessPass cpu_pass{&image,{}};
    engine::renderer::RenderGraph graph;
    if (!engine::postprocess::add_cpu_postprocess_pass(graph,cpu_pass) || !graph.compile() || !graph.execute()) return 1;
    std::unique_ptr<engine::rhi::Device> device;
    if (engine::rhi::Device::create({engine::rhi::Backend::Null,false},device) != engine::rhi::Result::Success) return 1;
    engine::renderer::Renderer renderer(*device);
    if (!renderer.begin_frame() || !renderer.draw(3) || !renderer.end_frame()) return 1;
    std::cout << "headless_scene entities=" << registry.alive_count()
              << " frames=" << renderer.frame_count() << " physics_y=" << body.position.y << '\n';
    return 0;
}

#include "engine/animation/animation.hpp"
#include "engine/animation/ecs_animation.hpp"
#include "engine/postprocess/postprocess.hpp"
#include "engine/sprites/canvas_legacy.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}
int main() {
    try {
        pa::Spring<float> spring;
        spring.x = 0.0F; spring.Step(1.0F, 1.0F / 60.0F);
        require(std::isfinite(spring.x) && spring.x > 0.0F, "spring did not advance");
        pa::VerletChain chain;
        chain.Init({0, 1, 0}, {-1, 0, 0}, 5, 0.25F);
        chain.Step({0, 1, 0}, 1.0F / 60.0F, 4);
        require(chain.p.size() == 5 && std::isfinite(chain.p.back().x), "Verlet chain failed");
        const auto squash = pa::SquashStretch({0, 3, 0}, 4.0F);
        require(squash.along >= 1.0F && squash.perp > 0.0F, "cartoon squash/stretch failed");
        require(std::isfinite(pa::Fbm1D(0.75F, 4, 19U)), "procedural noise failed");
        pa::GroundHit ground;
        ground.hit = true;
        ground.point = {0, 0, 0};
        ground.normal = {0, 1, 0};
        const auto foot = pa::SolveLeg({0, 1, 0}, {0, 0.1F, 0}, ground,
                                       {0, 1, 0}, {1, 0, 0}, pa::LegParams{}, 1.0F);
        require(std::isfinite(foot.ankle.y), "foot placement failed");
        const auto ik = pa::TwoBoneIK({0, 1, 0}, {0, 0, 0}, 0.6F, 0.6F, {1, 0, 0});
        require(std::isfinite(ik.knee.x) && std::isfinite(ik.knee.y), "IK returned non-finite joint");
        std::vector<pa::Boid> flock{{{0, 0, 0}, {1, 0, 0}}, {{1, 0, 0}, {-1, 0, 0}}};
        pa::StepBoids(flock, pa::BoidParams{}, 1.0F / 60.0F);
        require(std::isfinite(flock[0].p.x), "boid update failed");
        engine::ecs::Registry registry;
        const auto entity = registry.create();
        registry.emplace<engine::ecs::LocalTransform>(entity);
        auto& motion = registry.emplace<engine::animation::SpringMotion>(entity);
        motion.spring.x = {0, 0, 0}; motion.target = {1, 2, 3};
        engine::animation::update_spring_motion(registry, 1.0F / 60.0F);
        const auto position = registry.get<engine::ecs::LocalTransform>(entity).position;
        require(position.x > 0.0F && position.y > 0.0F && position.z > 0.0F,
                "ECS spring adapter did not update transform");
        const auto before_invalid_dt = position;
        engine::animation::update_spring_motion(registry, -1.0F);
        const auto after_invalid_dt = registry.get<engine::ecs::LocalTransform>(entity).position;
        require(after_invalid_dt.x == before_invalid_dt.x, "negative dt was not rejected");
        registry.destroy(entity);
        require(registry.alive_count() == 0, "ECS entity lifecycle regression");
        engine::postprocess::CpuImage image{2, 2, std::vector<float>(16, 0.25F)};
        engine::postprocess::CpuPostProcessPass pass{&image, {}};
        engine::renderer::RenderGraph graph;
        require(engine::postprocess::add_cpu_postprocess_pass(graph, pass), "post-process pass registration failed");
        require(graph.compile(), "post-process graph compile failed");
        require(graph.execute(), "post-process graph execution failed");
        require(image.rgba.size() == 16 && std::isfinite(image.rgba[0]), "post-process output invalid");
        engine::postprocess::CpuImage invalid{2, 2, {0.1F}};
        const auto before = invalid.rgba;
        require(!engine::postprocess::process_cpu(invalid, {}), "invalid image accepted");
        require(invalid.rgba == before, "invalid image was modified");
        auto malformed_settings = ue::RenderSettingsEx{};
        malformed_settings.grading.lutSize = 3;
        require(!engine::postprocess::process_cpu(image, malformed_settings),
                "malformed LUT was accepted");
        require(!engine::postprocess::valid_image(
                    engine::postprocess::CpuImage{0U, 2U, {}}),
                "zero-sized CPU image was accepted");
        std::cout << "Unrealistic Engine integration tests passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}

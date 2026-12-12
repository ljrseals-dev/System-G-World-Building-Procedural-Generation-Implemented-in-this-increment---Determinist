#include "engine/animation/animation.hpp"
#include "engine/animation/ecs_animation.hpp"
#include "engine/physics/physics.hpp"
#include "engine/postprocess/postprocess.hpp"
#include "engine/sprites/sprite.hpp"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    // 1. Procedural character motion: deterministic breathing + two-bone legs.
    const float breath = pa::Breathing(1.25F, 0.3F, 0.04F, 17U);
    pa::VerletChain tail;
    tail.Init({0.0F, 1.0F, 0.0F}, {-1.0F, 0.0F, 0.0F}, 7, 0.2F);
    tail.Step({0.0F, 1.0F, 0.0F}, 1.0F / 60.0F, 6);
    const auto leg = pa::TwoBoneIK({0.0F, 1.0F, 0.0F}, {0.2F, 0.0F, 0.0F},
                                   0.65F, 0.65F, {1.0F, 0.0F, 0.0F});

    // 2. Spring-driven follow-through.
    pa::Spring<pa::Vec3> spring;
    spring.x = {0.0F, 0.0F, 0.0F};
    spring.Step({1.0F, 0.5F, 0.0F}, 1.0F / 60.0F);

    // 3. Inverse-kinematic chain (two-bone analytic solve).
    const bool ik_reached = leg.reached;
    pa::GroundHit ground;
    ground.hit = true;
    ground.point = {0.2F, 0.0F, 0.0F};
    ground.normal = {0.0F, 1.0F, 0.0F};
    const auto foot_placement = pa::SolveLeg({0.2F, 1.0F, 0.0F}, {0.2F, 0.1F, 0.0F},
        ground, {0.0F, 1.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, pa::LegParams{}, 1.0F);
    const float procedural_noise = pa::Fbm1D(0.5F, 4, 42U);

    // 4. Boids / flock simulation.
    std::vector<pa::Boid> flock{
        {{-0.5F, 0.0F, 0.0F}, {0.5F, 0.0F, 0.0F}},
        {{0.5F, 0.0F, 0.0F}, {-0.5F, 0.0F, 0.0F}},
        {{0.0F, 0.75F, 0.0F}, {0.0F, -0.5F, 0.0F}}
    };
    pa::StepBoids(flock, pa::BoidParams{}, 1.0F / 60.0F);

    // 5. Cartoon ball: squash/stretch response from velocity.
    const auto squash = pa::SquashStretch({0.0F, 4.0F, 0.0F}, 5.0F);

    // 6. Sprite animation and CPU compositing.
    using namespace engine::sprites;
    const std::vector<Color> texels{{255, 80, 40, 255}, {40, 180, 220, 255}};
    const auto texture = SpriteTexture::rgba(2, 1, texels);
    SpriteAnimation sprite_animation;
    const bool frames_ok = sprite_animation.set_frames(
        {{{0, 0, 1, 1}, 100U, 1U}, {{1, 0, 1, 1}, 100U, 2U}});
    static_cast<void>(sprite_animation.update(125U));
    SpriteSurface surface(8, 4);
    surface.clear({8, 12, 18, 255});
    SpriteRenderer sprite_renderer(surface);
    sprite_renderer.begin_frame();
    Sprite sprite;
    sprite.texture = &texture;
    sprite.source = sprite_animation.current_frame();
    sprite.x = 3.0F;
    sprite.y = 1.0F;
    const bool sprite_submitted = sprite_renderer.submit(sprite);
    const bool sprite_flushed = sprite_renderer.flush();

    // 7-8. Color grading, tone mapping and bloom CPU reference processing.
    engine::postprocess::CpuImage hdr{2U, 2U, std::vector<float>(16U, 1.25F)};
    ue::RenderSettingsEx settings;
    settings.bloom.threshold = 0.8F;
    settings.bloom.intensity = 0.08F;
    settings.grading.saturation = 1.05F;
    const bool postprocessed = engine::postprocess::process_cpu(hdr, settings);

    // 9. Combined headless ECS + physics + render graph + Null RHI scene.
    engine::ecs::Registry registry;
    const auto actor = registry.create();
    registry.emplace<engine::ecs::LocalTransform>(actor);
    auto& spring_component = registry.emplace<engine::animation::SpringMotion>(actor);
    spring_component.target = {0.25F, 1.0F, 0.0F};
    engine::animation::update_spring_motion(registry, 1.0F / 60.0F);

    engine::physics::RigidBody body;
    body.force = {0.0F, -9.81F, 0.0F};
    engine::physics::integrate(body, 1.0F / 60.0F);

    engine::postprocess::CpuPostProcessPass post_pass{&hdr, settings};
    engine::renderer::RenderGraph graph;
    const bool pass_added = engine::postprocess::add_cpu_postprocess_pass(graph, post_pass);
    const bool graph_compiled = pass_added && graph.compile();
    const bool graph_executed = graph_compiled && graph.execute();

    std::cout << "Unrealistic Engine unified showcase\n"
              << "character_breath=" << breath << " ik_reached=" << ik_reached << '\n'
              << "spring_x=" << spring.x.x << " chain_points=" << tail.p.size()
              << " flock_count=" << flock.size() << '\n'
              << "cartoon_stretch=" << squash.along << " foot_y=" << foot_placement.ankle.y
              << " procedural_noise=" << procedural_noise << '\n'
              << "sprite_frames=" << frames_ok
              << " sprite_composite=" << (sprite_submitted && sprite_flushed) << '\n'
              << "cpu_postprocess=" << postprocessed << " render_graph=" << graph_executed
              << " physics_y=" << body.position.y << '\n';
    return (frames_ok && sprite_submitted && sprite_flushed && postprocessed && graph_executed)
        ? 0 : 1;
}

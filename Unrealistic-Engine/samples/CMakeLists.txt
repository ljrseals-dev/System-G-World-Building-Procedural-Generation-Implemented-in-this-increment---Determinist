add_executable(engine_smoke engine_smoke.cpp)
target_link_libraries(engine_smoke PRIVATE engine-renderer engine_options)
engine_set_strict_warnings(engine_smoke)
engine_enable_sanitizers(engine_smoke)

# Deterministic integration scene exercises ECS, transforms, physics, render graph,
# editor profiling, and Null RHI submission in one executable.
add_executable(engine_scene_integration scene_integration.cpp)
target_link_libraries(engine_scene_integration PRIVATE
    engine-editor engine-physics engine-renderer engine_options
)
engine_set_strict_warnings(engine_scene_integration)
engine_enable_sanitizers(engine_scene_integration)

if(ENGINE_BUILD_TESTS)
    add_test(NAME engine_scene_integration COMMAND engine_scene_integration)
endif()

# Modern Cinema nine-stage scene; writes cinema_NN_<stage>.ppm to its argument directory.
add_executable(engine_cinema_scene cinema_scene.cpp)
target_link_libraries(engine_cinema_scene PRIVATE engine-cinema engine_options)
engine_set_strict_warnings(engine_cinema_scene)
engine_enable_sanitizers(engine_cinema_scene)

if(ENGINE_BUILD_TESTS)
    add_test(NAME engine_cinema_scene
             COMMAND engine_cinema_scene ${CMAKE_CURRENT_BINARY_DIR})
endif()

# stdio MCP server exposing the Modern Cinema toolset (see docs/MCP.md).
add_executable(engine_mcp_server mcp_server.cpp)
target_link_libraries(engine_mcp_server PRIVATE engine-mcp engine_options)
engine_set_strict_warnings(engine_mcp_server)
engine_enable_sanitizers(engine_mcp_server)

add_executable(engine_unrealistic_showcase unrealistic_showcase.cpp)
target_link_libraries(engine_unrealistic_showcase PRIVATE
    engine-animation engine-postprocess engine-physics engine-ecs
    engine-sprites engine-renderer engine-rhi engine_options
)
engine_set_strict_warnings(engine_unrealistic_showcase)
engine_enable_sanitizers(engine_unrealistic_showcase)

set(UNREALISTIC_DEMO_SOURCES
    01_procedural_character
    02_spring_motion
    03_inverse_kinematics
    04_boids_flock
    05_cartoon_ball
    06_sprite_animation
    07_color_grading_tonemap
    08_bloom_reference
    09_headless_integrated_scene
)
foreach(demo IN LISTS UNREALISTIC_DEMO_SOURCES)
    add_executable(unrealistic_${demo} unrealistic/${demo}.cpp)
    target_link_libraries(unrealistic_${demo} PRIVATE
        engine-animation engine-postprocess engine-physics engine-ecs
        engine-sprites engine-renderer engine-rhi engine_options
    )
    engine_set_strict_warnings(unrealistic_${demo})
    engine_enable_sanitizers(unrealistic_${demo})
endforeach()

# Backend-independent adaptive music arrangement preview; does not render PCM audio.
add_executable(engine_adaptive_music_demo adaptive_music_demo.cpp)
target_link_libraries(engine_adaptive_music_demo PRIVATE engine-audio engine-variables engine_options)
engine_set_strict_warnings(engine_adaptive_music_demo)
engine_enable_sanitizers(engine_adaptive_music_demo)

# System G deterministic procedural world preview.
add_executable(engine_world_demo ../engine-world/examples/world_demo.cpp)
target_link_libraries(engine_world_demo PRIVATE engine-world engine_options)
engine_set_strict_warnings(engine_world_demo)
engine_enable_sanitizers(engine_world_demo)

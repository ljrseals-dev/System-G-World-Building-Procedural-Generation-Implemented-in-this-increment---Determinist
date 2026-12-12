add_library(engine-world STATIC src/world.cpp)
target_include_directories(engine-world PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(engine-world PUBLIC engine-core engine_options)
target_compile_features(engine-world PUBLIC cxx_std_20)
engine_set_strict_warnings(engine-world)
engine_enable_sanitizers(engine-world)
add_library(Engine::World ALIAS engine-world)

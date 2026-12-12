add_library(engine-audio STATIC
    src/adaptive_music.cpp
)
target_include_directories(engine-audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(engine-audio PUBLIC engine-variables engine-core engine_options)
target_compile_features(engine-audio PUBLIC cxx_std_20)
engine_set_strict_warnings(engine-audio)
engine_enable_sanitizers(engine-audio)
add_library(Engine::Audio ALIAS engine-audio)

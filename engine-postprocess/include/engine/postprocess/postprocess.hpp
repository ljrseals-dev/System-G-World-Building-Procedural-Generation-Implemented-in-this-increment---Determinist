#pragma once

#include "engine/renderer/renderer.hpp"
#include "ue/coefficients.hpp"
#include "ue/tonemap.hpp"
#include "ue/bloom.hpp"
#include "ue/color_grading.hpp"
#include "ue/render_pipeline.hpp"

#include <cmath>
#include <stdexcept>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace engine::postprocess {

// CPU reference image: tightly packed linear/HDR RGBA float pixels.
struct CpuImage {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::vector<float> rgba;
};

[[nodiscard]] inline bool valid_image(const CpuImage& image) noexcept {
    if (image.width == 0 || image.height == 0 ||
        image.width > static_cast<std::uint32_t>(std::numeric_limits<int>::max()) ||
        image.height > static_cast<std::uint32_t>(std::numeric_limits<int>::max())) return false;
    constexpr std::size_t channels = 4;
    const auto w = static_cast<std::size_t>(image.width);
    const auto h = static_cast<std::size_t>(image.height);
    if (w > std::numeric_limits<std::size_t>::max() / h) return false;
    const auto pixels = w * h;
    if (pixels > std::numeric_limits<std::size_t>::max() / channels) return false;
    return image.rgba.size() == pixels * channels;
}

[[nodiscard]] inline bool valid_settings(const ue::RenderSettingsEx& settings) noexcept {
    const auto& b = settings.bloom;
    const auto& g = settings.grading;
    if (b.levels < 1 || b.levels > 16 || b.threshold < 0.0F ||
        b.intensity < 0.0F || !(g.gamma > 0.0F) ||
        g.saturation < 0.0F || g.contrast < 0.0F || g.gain < 0.0F ||
        !std::isfinite(settings.exposureEV100) ||
        !std::isfinite(settings.exposureCompensation) ||
        !std::isfinite(b.threshold) || !std::isfinite(b.intensity) ||
        !std::isfinite(g.gamma) || !std::isfinite(g.saturation) ||
        !std::isfinite(g.contrast) || !std::isfinite(g.gain)) return false;
    if (g.lutSize == 0) return g.lut.empty();
    if (g.lutSize < 2) return false;
    const auto n = static_cast<std::size_t>(g.lutSize);
    if (n > std::numeric_limits<std::size_t>::max() / n) return false;
    const auto n2 = n * n;
    if (n2 > std::numeric_limits<std::size_t>::max() / n) return false;
    const auto n3 = n2 * n;
    if (n3 > std::numeric_limits<std::size_t>::max() / 4) return false;
    if (g.lut.size() != n3 * 4) return false;
    for (float value : g.lut) if (!std::isfinite(value)) return false;
    return true;
}

// Transactional CPU processing: invalid input/settings leave the source image unchanged.
[[nodiscard]] inline bool process_cpu(CpuImage& image, const ue::RenderSettingsEx& settings) {
    if (!valid_image(image) || !valid_settings(settings)) return false;
    CpuImage processed = image;
    ue::RenderPipeline{}.Process(processed.rgba, static_cast<int>(processed.width),
                                 static_cast<int>(processed.height), settings);
    for (float value : processed.rgba) if (!std::isfinite(value)) return false;
    image.rgba.swap(processed.rgba);
    return true;
}

// Adds an explicit render-graph pass with declared resource dependencies.\n// The CpuPostProcessPass object and its CpuImage must outlive graph execution;\n// RenderGraph stores the callback by reference through the pass object.
// The callback executes the deterministic CPU reference path; this is not GPU execution.
struct CpuPostProcessPass {
    CpuImage* image = nullptr;
    ue::RenderSettingsEx settings{};
};

[[nodiscard]] inline bool add_cpu_postprocess_pass(
    engine::renderer::RenderGraph& graph, CpuPostProcessPass& pass,
    std::string name = "cpu-postprocess") {
    if (pass.image == nullptr) return false;
    engine::renderer::RenderPass render_pass;
    render_pass.name = std::move(name);
    render_pass.reads = {"scene.hdr"};
    render_pass.writes = {"scene.ldr"};
    render_pass.execute = [&pass] {
        if (!process_cpu(*pass.image, pass.settings)) {
            throw std::runtime_error("CPU post-process input or settings are invalid");
        }
    };
    return graph.add_pass(std::move(render_pass));
}

} // namespace engine::postprocess

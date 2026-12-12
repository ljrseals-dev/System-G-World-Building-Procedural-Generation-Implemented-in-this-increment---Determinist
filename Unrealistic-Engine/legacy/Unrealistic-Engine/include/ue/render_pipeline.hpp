#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include "ue/tonemap.hpp"
#include "ue/bloom.hpp"
#include "ue/color_grading.hpp"

namespace ue {

struct RenderSettingsEx {
    float exposureEV100 = 0.0f;
    float exposureCompensation = 0.0f;  // EV bias
    BloomSettings bloom;
    ColorGradingSettings grading;
};

class RenderPipeline {
public:
    // In-place: HDR linear RGBA -> bloom -> exposure -> ACES -> grading -> gamma
    void Process(std::vector<float>& rgba, int w, int h,
                 const RenderSettingsEx& s) const {
        // 1. Bloom (still HDR)
        Bloom bloom;
        bloom.Apply(rgba, w, h, s.bloom);

        // 2. Exposure (EV100 → multiplier)
        float exposure = std::exp2(s.exposureEV100 + s.exposureCompensation);
        for (size_t i = 0; i < rgba.size(); i += 4) {
            rgba[i]   *= exposure;
            rgba[i+1] *= exposure;
            rgba[i+2] *= exposure;
        }

        // 3. ACES tonemap (per pixel)
        for (size_t i = 0; i < rgba.size(); i += 4) {
            TonemapACESRGB(rgba[i], rgba[i+1], rgba[i+2]);
        }

        // 4. Colour grading (LDR)
        for (size_t i = 0; i < rgba.size(); i += 4) {
            ApplyColorGrading(rgba[i], rgba[i+1], rgba[i+2], s.grading);
        }

        // 5. Gamma 2.2 (for display)
        for (size_t i = 0; i < rgba.size(); i += 4) {
            rgba[i]   = std::pow(std::clamp(rgba[i], 0.0f, 1.0f), 1.0f/2.2f);
            rgba[i+1] = std::pow(std::clamp(rgba[i+1], 0.0f, 1.0f), 1.0f/2.2f);
            rgba[i+2] = std::pow(std::clamp(rgba[i+2], 0.0f, 1.0f), 1.0f/2.2f);
        }
    }
};

}  // namespace ue

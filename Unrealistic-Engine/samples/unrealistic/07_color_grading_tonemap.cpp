#include "engine/postprocess/postprocess.hpp"
#include <iostream>
int main() {
    float r = 2.0F, g = 1.0F, b = 0.5F;
    ue::TonemapACESRGB(r, g, b);
    ue::ColorGradingSettings settings;
    settings.saturation = 1.1F;
    settings.contrast = 1.05F;
    ue::ApplyColorGrading(r, g, b, settings);
    std::cout << "color_grading_tonemap rgb=" << r << ',' << g << ',' << b << '\n';
    return 0;
}

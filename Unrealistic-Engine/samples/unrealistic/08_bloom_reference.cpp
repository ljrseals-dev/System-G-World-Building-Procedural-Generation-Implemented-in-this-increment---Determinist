#include "engine/postprocess/postprocess.hpp"
#include <iostream>
#include <vector>
int main() {
    std::vector<float> hdr(4U * 4U * 4U, 0.0F);
    for (std::size_t i = 0; i < hdr.size(); i += 4U) {
        hdr[i] = 0.1F; hdr[i+1U] = 0.1F; hdr[i+2U] = 0.1F; hdr[i+3U] = 1.0F;
    }
    hdr[0] = hdr[1] = hdr[2] = 4.0F;
    ue::BloomSettings settings;
    settings.threshold = 0.8F;
    settings.intensity = 0.2F;
    ue::Bloom{}.Apply(hdr, 4, 4, settings);
    std::cout << "bloom_reference bright_pixel_r=" << hdr[0] << '\n';
    return hdr[0] > 4.0F ? 0 : 1;
}

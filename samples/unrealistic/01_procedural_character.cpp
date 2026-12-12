#include "engine/animation/animation.hpp"
#include <iostream>
int main() {
    const float breath = pa::Breathing(2.0F, 0.25F, 0.03F, 7U);
    pa::GroundHit ground{ {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, true };
    const auto leg = pa::SolveLeg({0.0F, 1.0F, 0.0F}, {0.15F, 0.1F, 0.0F},
        ground, {0.0F, 1.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, pa::LegParams{}, 1.0F);
    std::cout << "procedural_character breath=" << breath << " ankle_y=" << leg.ankle.y << '\n';
    return 0;
}

#include "engine/animation/animation.hpp"
#include <iostream>
int main() {
    pa::VerletChain chain;
    chain.Init({0.0F, 1.0F, 0.0F}, {-1.0F, 0.0F, 0.0F}, 8, 0.2F);
    chain.Step({0.0F, 1.0F, 0.0F}, 1.0F / 60.0F, 8);
    const auto result = pa::TwoBoneIK({0.0F, 1.0F, 0.0F}, {0.2F, 0.1F, 0.0F},
                                      0.65F, 0.65F, {1.0F, 0.0F, 0.0F});
    std::cout << "ik_chain points=" << chain.p.size() << " reached=" << result.reached
              << " knee_y=" << result.knee.y << '\n';
    return chain.p.size() == 8 ? 0 : 1;
}

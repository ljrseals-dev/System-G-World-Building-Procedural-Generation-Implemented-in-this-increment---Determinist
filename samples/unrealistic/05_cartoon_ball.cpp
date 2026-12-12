#include "engine/animation/animation.hpp"
#include <iostream>
int main() {
    pa::Spring<pa::Vec3> ball;
    ball.x = {0.0F, 2.0F, 0.0F};
    ball.Step({0.0F, 0.0F, 0.0F}, 1.0F / 60.0F);
    const auto squash = pa::SquashStretch({0.0F, -5.0F, 0.0F}, 5.0F, 1.5F);
    std::cout << "cartoon_ball y=" << ball.x.y << " stretch=" << squash.along
              << " width_scale=" << squash.perp << '\n';
    return squash.along >= 1.0F ? 0 : 1;
}

#include "engine/animation/animation.hpp"
#include <iostream>
int main() {
    pa::Spring<pa::Vec3> spring;
    spring.x = {0.0F, 0.0F, 0.0F};
    for (int i = 0; i < 60; ++i) spring.Step({1.0F, 2.0F, 0.0F}, 1.0F / 60.0F);
    std::cout << "spring_motion x=" << spring.x.x << " y=" << spring.x.y << '\n';
    return (spring.x.x > 0.9F && spring.x.y > 1.8F) ? 0 : 1;
}

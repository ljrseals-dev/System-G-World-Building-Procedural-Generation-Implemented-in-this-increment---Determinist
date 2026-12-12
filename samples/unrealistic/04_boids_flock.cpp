#include "engine/animation/animation.hpp"
#include <iostream>
#include <vector>
int main() {
    std::vector<pa::Boid> flock{
        {{-1.0F, 0.0F, 0.0F}, {0.5F, 0.1F, 0.0F}},
        {{1.0F, 0.0F, 0.0F}, {-0.5F, 0.0F, 0.0F}},
        {{0.0F, 1.0F, 0.0F}, {0.0F, -0.5F, 0.0F}}
    };
    for (int i = 0; i < 120; ++i) pa::StepBoids(flock, pa::BoidParams{}, 1.0F / 60.0F);
    std::cout << "boids_flock count=" << flock.size() << " x0=" << flock.front().p.x << '\n';
    return 0;
}

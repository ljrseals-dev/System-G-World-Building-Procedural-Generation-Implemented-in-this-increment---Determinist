#include "engine/sprites/sprite.hpp"
#include <iostream>
#include <vector>
int main() {
    using namespace engine::sprites;
    const std::vector<Color> pixels{{255, 80, 40, 255}, {40, 180, 220, 255}};
    const auto texture = SpriteTexture::rgba(2, 1, pixels);
    SpriteAnimation animation;
    if (!texture.valid() || !animation.set_frames({{{0,0,1,1},100,1},{{1,0,1,1},100,2}})) return 1;
    static_cast<void>(animation.update(125));
    SpriteSurface target(16, 8);
    target.clear({0,0,0,255});
    SpriteRenderer renderer(target);
    renderer.begin_frame();
    Sprite sprite;
    sprite.texture = &texture;
    sprite.source = animation.current_frame();
    sprite.x = 4.0F;
    sprite.y = 3.0F;
    const bool ok = renderer.submit(sprite) && renderer.flush();
    std::cout << "sprite_animation frame=" << animation.frame_index()
              << " pixel_r=" << static_cast<int>(target.pixel(4,3).r) << '\n';
    return ok ? 0 : 1;
}

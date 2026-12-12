#pragma once

// Compatibility facade for Unrealistic Engine's immediate-mode CPU debug Canvas.
// This is separate from SpriteRenderer, which composites textured RGBA/Indexed4 sprites.
#include <eng/canvas.hpp>

namespace engine::sprites {
using LegacyCanvas = ::eng::Canvas;
using LegacyCanvasColor = ::eng::Color;
using LegacyCanvasView = ::eng::View;
using LegacyCanvasRect = ::eng::IRect;
} // namespace engine::sprites

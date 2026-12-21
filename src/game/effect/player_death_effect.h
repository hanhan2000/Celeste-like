#pragma once

#include "engine/render/texture.h"
#include "engine/math/vec.h"
#include "engine/render/canvas_item.h"
#include "engine/render/color.h"

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class Canvas2D;
class CanvasSpace;
}

namespace celeste::game {

class PlayerDeathEffect final : public render::CanvasItem {
public:
  static constexpr float DURATION = 0.8f;

private:
  render::Subtexture hair;
  math::Vec2 center;
  render::Color hairColor = render::Color::fromHex(0xAC3232);
  float elapsed = 0.0f;
  bool active = false;

public:
  PlayerDeathEffect(asset::AssetScope &assets, render::CanvasSpace &space,
                    int order);

  void play(const math::Vec2 &center, int dashes);
  void update(float dt);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

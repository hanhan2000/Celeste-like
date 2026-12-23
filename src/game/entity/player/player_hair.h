#pragma once

#include "engine/math/vec.h"
#include "engine/render/color.h"
#include "game/entity/player/player_snapshot.h"

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class Canvas2D;
class Texture;
} // namespace celeste::render

namespace celeste::game {

class PlayerHair {
public:
  static constexpr render::Color NORMAL_COLOR =
      render::Color::fromHex(0xAC3232);
  static constexpr render::Color USED_COLOR = render::Color::fromHex(0x44B7FF);

private:
  static constexpr int NODE_COUNT = PlayerSnapshot::HAIR_NODE_COUNT;

  static constexpr render::Color TWO_DASH_COLOR =
      render::Color::fromHex(0xFF6DEF);
  static constexpr render::Color FLASH_COLOR{1.0f, 1.0f, 1.0f, 1.0f};

  static constexpr float FLASH_TIME = .05f;

  render::Texture *hairTexture = nullptr;
  render::Texture *bangsTexture = nullptr;

  math::Vec2 nodes[NODE_COUNT];
  math::Vec2 previousNode[NODE_COUNT];
  math::Vec2 displayNodes[NODE_COUNT];

  bool facingRight = false;
  bool initialized = false;

  render::Color color = PlayerHair::NORMAL_COLOR;

  int lastDashes = 0;
  float flashTimer = 0.0f;
  bool colorInitialized = false;

public:
  explicit PlayerHair(asset::AssetScope &assets);

  void update(float dt, const math::Vec2 &head, bool facingRight);

  void reset();

  void updateColor(float dt, int dashes, int maxDashes);

  void present(float alpha, const math::Vec2 &head, bool facingRight);

  void capture(PlayerSnapshot &snapshot) const;

  void draw(render::Canvas2D &canvas, int depth, float horizontalScale) const;
};

} // namespace celeste::game

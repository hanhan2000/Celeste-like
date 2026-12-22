#pragma once

#include "engine/render/color.h"
#include "engine/render/texture.h"
#include "game/entity/obstacle/solid_block.h"

#include <array>
#include <vector>

namespace celeste::game {

class TextureAtlas;
class Room;
struct EntityData;

class CassetteBlock : public SolidBlock {
private:
  int index = 0;
  bool active = false;
  render::Color color;

  std::array<render::Subtexture, 16> solidTiles;
  std::array<std::array<render::Subtexture, 16>, 4> pressedTiles;

  static render::Color colorForIndex(int index);

public:
  CassetteBlock(const math::Vec2 &position, float width, float height,
                int index);

  static void spawn(Room &room, const EntityData &data);

  void onAttach() override;

  void setActive(bool active);

  int getIndex() const { return this->index; }

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

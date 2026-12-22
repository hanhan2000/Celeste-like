#pragma once

#include "engine/render/texture.h"
#include "engine/math/vec.h"
#include "game/entity/decorator/decorator.h"

namespace celeste::game {

class TextureAtlas;
struct EntityData;
class Room;

class Lamp : public Decorator {
private:
  render::Subtexture frame;

public:
  Lamp(const math::Vec2 &position, bool broken, const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

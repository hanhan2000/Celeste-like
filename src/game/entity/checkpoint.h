#pragma once

#include "engine/render/texture.h"
#include "engine/entity/entity2d.h"

#include <string>

namespace celeste::game {

class TextureAtlas;
struct EntityData;
class Room;

class Checkpoint : public entity::Entity2D {
private:
  render::Subtexture frame;
  bool triggered = false;

public:
  Checkpoint(const math::Vec2 &position, const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void onRoomActivated(const std::string &room);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

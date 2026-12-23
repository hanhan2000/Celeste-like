#pragma once

#include "engine/render/texture.h"
#include "engine/entity/entity2d.h"
#include "game/map/room_entity.h"

#include <string>

namespace celeste::game {

class TextureAtlas;
struct EntityData;
class Room;

class Checkpoint : public entity::Entity2D, public RoomEntity {
private:
  render::Subtexture frame;
  bool triggered = false;

public:
  Checkpoint(const math::Vec2 &position, const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  RoomEntityPhase getRoomPhase() const override {
    return RoomEntityPhase::Checkpoint;
  }

  void onRoomActivate(Room &room) override;

  void onRoomActivated(const std::string &room);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

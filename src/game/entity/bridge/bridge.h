#pragma once

#include "engine/entity/entity2d.h"
#include "engine/math/vec.h"
#include "game/map/room_entity.h"
#include "game/physics/one_way_platform_interaction.h"

#include <memory>
#include <random>
#include <vector>

namespace celeste::physics {
class PhysicsWorld2D;
}

namespace celeste::render {
class Canvas2D;
}

namespace celeste::game {

class BridgeTile;
class Room;
class Player;
class TextureAtlas;
struct EntityData;

class Bridge : public entity::Entity2D, public RoomEntity {
private:
  const Player *player = nullptr;

  OneWayPlatformInteraction2D oneWay;

  std::vector<std::unique_ptr<BridgeTile>> tiles;
  std::vector<BridgeTile *> liveTiles;

  std::mt19937 random{0};

  math::Vec2 position;
  float width = 0.0f;
  float collapseTimer = 0.0f;

  bool started = false;
  bool ended = false;
  bool collapseA = false;
  bool collapseB = false;

  void updateCollapse(float dt);

  void scheduleLeftTile(float delay);

public:
  Bridge(const math::Vec2 &position, float width, float gapStartX,
         float gapEndX, float levelBottom, const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  RoomEntityPhase getRoomPhase() const override {
    return RoomEntityPhase::Bridge;
  }

  void onRoomUpdate(float dt, Player &) override { this->update(dt); }

  void onRoomActivate(Room &room) override;

  void onRoomDeactivate() override;

  void activate(physics::PhysicsWorld2D &world);

  void deactivate();

  void stopCollapseLoop();

  bool isDeckAt(const math::Vec2 &point) const;

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

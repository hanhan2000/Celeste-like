#pragma once

#include "engine/event/event_manager.h"
#include "engine/render/texture.h"
#include "game/entity/decorator/decorator.h"

#include <string>
#include <vector>

namespace celeste::game {

class Room;
class PlayerDashEvent;
class TextureAtlas;
struct EntityData;

class ForsakenCitySatellite : public Decorator {
private:
  Room &room;
  math::Vec2 position;
  math::Vec2 gemSpawnPosition;

  bool solved = false;
  std::vector<std::string> recentInputs;
  std::vector<event::EventManager::Subscription> subscriptions;
  render::Subtexture dish;

  void onDash(const PlayerDashEvent &event);
  void solve();

public:
  ForsakenCitySatellite(Room &room, const math::Vec2 &position,
                        const math::Vec2 &gemSpawnPosition,
                         const TextureAtlas &atlas);
  ~ForsakenCitySatellite() override;

  static void spawn(Room &room, const EntityData &data);

  void onAttach() override;
  void update(float dt) override;
  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

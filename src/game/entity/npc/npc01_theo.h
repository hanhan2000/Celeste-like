#pragma once

#include "engine/render/texture.h"
#include "engine/script/task_runner.h"
#include "game/entity/decorator/decorator.h"

#include <vector>

namespace celeste::game {

class Room;
class Player;
struct EntityData;

// 第一章篝火旁的西奥：靠近后按上键开始对话，连续六段对白。
class NPC01Theo : public Decorator {
private:
  Room &room;
  math::Vec2 position;

  int conversation = 0;
  bool talking = false;
  bool finished = false;
  bool wasUp = false;
  float time = 0.0f;

  script::TaskHandle task;
  std::vector<render::Subtexture> frames;

  script::Task talk(Player &player);

public:
  NPC01Theo(Room &room, const math::Vec2 &position);

  static void spawn(Room &room, const EntityData &data);

  void onAttach() override;

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

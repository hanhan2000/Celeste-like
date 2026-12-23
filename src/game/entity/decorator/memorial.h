#pragma once

#include "engine/render/texture.h"
#include "engine/script/task_runner.h"
#include "game/entity/decorator/decorator.h"

namespace celeste::game {

class Room;
struct EntityData;

class Memorial : public Decorator {
private:
  Room &room;
  math::Vec2 position;
  render::Subtexture frame;

  bool wasInside = false;
  script::TaskHandle task;

  script::Task showText();

public:
  Memorial(Room &room, const math::Vec2 &position);

  static void spawn(Room &room, const EntityData &data);

  void onAttach() override;
  void update(float dt) override;
  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

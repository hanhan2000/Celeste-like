#pragma once

#include "engine/render/texture.h"
#include "game/entity/decorator/decorator.h"

#include <string>
#include <utility>

namespace celeste::game {

class Room;
struct EntityData;

class LightBeam : public Decorator {
private:
  math::Vec2 position;
  int lightWidth = 0;
  int lightLength = 0;
  float rotation = 0.0f;
  std::string flag;
  float alpha = 0.0f;
  float timer = 0.0f;
  render::Subtexture beam;

public:
  LightBeam(const math::Vec2 &position, int lightWidth, int lightLength,
            float rotation, std::string flag);

  static void spawn(Room &room, const EntityData &data);

  void onAttach() override;
  void update(float dt) override;
  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

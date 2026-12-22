#pragma once

#include "game/entity/decorator/decorator.h"

namespace celeste::render {
class Canvas2D;
}

namespace celeste::game {

class Room;

class CassetteBlockManager : public Decorator {
private:
  Room &room;
  int currentIndex = 0;
  int maxIndex = 2;
  float beatTimer = 0.0f;

  bool applyIndex(int index);

public:
  explicit CassetteBlockManager(Room &room);

  void draw(render::Canvas2D &) override {}

  void update(float dt) override;
};

} // namespace celeste::game

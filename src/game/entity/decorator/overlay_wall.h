#pragma once

#include "game/asset/autotiler.h"
#include "game/entity/decorator/decorator.h"

namespace celeste::game {

class Room;
struct EntityData;

class OverlayWall : public Decorator {
protected:
  char tileType = '3';
  math::Vec2 position;
  float width = 0.0f;
  float height = 0.0f;
  float alpha = 1.0f;
  Autotiler::TileMap tiles;

public:
  OverlayWall(const math::Vec2 &position, float width, float height,
              const std::string &tileType);

  void onAttach() override;

  void update(float) override {}

  void draw(render::Canvas2D &canvas) override;
};

class FakeWall : public OverlayWall {
private:
  bool fading = false;
  bool revealSound = false;

public:
  FakeWall(const math::Vec2 &position, float width, float height,
           const std::string &tileType, bool revealSound);

  static void spawn(Room &room, const EntityData &data);

  void update(float dt) override;
};

class CoverupWall : public OverlayWall {
public:
  CoverupWall(const math::Vec2 &position, float width, float height,
              const std::string &tileType);

  static void spawn(Room &room, const EntityData &data);
};

} // namespace celeste::game

#pragma once

#include "game/asset/autotiler.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/entity/obstacle/platform.h"

namespace celeste::game {

// 由关卡机制生成的实体方块，提供脚下一体化碰撞与自动瓦片绘制。
class SolidBlock : public Obstacle, public Platform {
protected:
  char tileType = '3';
  math::Vec2 renderPosition;
  Autotiler::TileMap tiles;
  bool solid = true;

  bool hasPlayerRider(const Player &player) const;
  bool overlapsPlayer(const Player &player) const;
  void setSolid(bool value);
  void setTileType(const std::string &value);

public:
  SolidBlock(const math::Vec2 &position, float width, float height,
             const std::string &tileType);

  const physics::Body2D *getSolidBody() const override;

  void onAttach() override;

  void checkTrigger(Player &) override {}

  void trigger() override {}

  void update(float) override {}

  void present(float alpha) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

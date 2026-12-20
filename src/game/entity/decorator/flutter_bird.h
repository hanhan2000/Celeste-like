#pragma once

#include "engine/animation/animation_player.h"
#include "engine/math/vec.h"
#include "game/entity/decorator/decorator.h"

namespace celeste::game {

class FlutterBird : public Decorator {
private:
  animation::AnimationPlayer animationPlayer;

public:
  explicit FlutterBird(const math::Vec2 &position);

  void onAttach() override;

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

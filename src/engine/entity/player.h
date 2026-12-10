#pragma once

#include "engine/asset/animation.h"
#include "entity.h"

#include "engine/asset/asset.h"

class Player : public Entity2D {
private:
  const char *name;
  AssetManager *assetManager;

  static EntityAnimationManager constractor() {
    return EntityAnimationManager();
  }

public:
  // 简单编写构造方法，未来可能重构 Entity 相关实现
  Player(AssetManager *assetManager) : Entity2D(50, 50) {
    this->assetManager = assetManager;

    EntityAnimationManager *animationManager = new EntityAnimationManager();

    animationManager->setAnimation(
        EntityState::IDLE,
        *this->assetManager->get<Animation>("entity/player/idle"));

    this->animationManager = animationManager;
  }
};

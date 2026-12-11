#pragma once

#include "engine/asset/animation.h"
#include "engine/entity/entity.h"
#include "engine/physics/body.h"

#include "engine/asset/asset.h"
#include "engine/physics/vec.h"

class Player : public SimpleEntity2D {
private:
  AssetManager *assetManager;

  static EntityAnimationManager constractor() {
    return EntityAnimationManager();
  }

public:
  ~Player() override {}

  // 简单编写构造方法，未来可能重构 Entity 相关实现
  Player(AssetManager *assetManager) {
    this->assetManager = assetManager;

    EntityAnimationManager *animationManager = new EntityAnimationManager();

    animationManager->setAnimation(
        EntityState::IDLE,
        *this->assetManager->get<Animation>("entity/player/idle"));

    this->animationManager = animationManager;

    this->body->setSize({50, 50});
    this->body->setMode(BodyMode::DYNAMIC);
    this->body->setPosition({this->getX(), this->getY()});
  }
};

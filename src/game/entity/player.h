#pragma once

#include "engine/asset/animation.h"
#include "engine/entity/entity.h"
#include "engine/physics/body.h"

#include "engine/asset/asset.h"
#include "engine/physics/vec.h"
#include "engine/render/paint.h"

class Player : public SimpleEntity2D {
private:
  AssetManager *assetManager;

public:
  ~Player() override {}

  // 简单编写构造方法，未来可能重构 Entity 相关实现
  Player(AssetManager *assetManager) {
    this->assetManager = assetManager;

    EntityAnimationManager *animationManager = new EntityAnimationManager();

    animationManager->setAnimation(
        EntityState::IDLE,
        this->assetManager->get<SimpleAnimation>("animation/player/idle.json"));

    this->animationManager = animationManager;

    this->body->setSize({8.0f, 11.0f});
    this->body->setMode(BodyMode::DYNAMIC);
    this->body->setPosition({this->getX(), this->getY()});
  }

  void update(float dt) override;

  void draw(Paint &paint) override;

  Vec2 getCenter() const;

  Vec2 getFoot() const;
};

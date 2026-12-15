#pragma once

#include "engine/asset/animation.h"
#include "engine/core/transform.h"
#include "engine/entity/attribute.h"
#include "engine/physics/body.h"
#include "engine/render/paint.h"

#include <glad/gl.h>
#include <memory>
#include <string>
#include <unordered_map>

class EntityAnimationManager {
private:
  /** 当前 EntityState，用于动画切换 */
  std::string currentState = "idle";

  std::unordered_map<std::string, Animation *> animations;

public:
  EntityAnimationManager();
  ~EntityAnimationManager();

  void setAnimation(std::string state, Animation *animation);

  void play(const std::string &state, float dt);

  const Frame *getCurrentFrame() const {
    const auto it = this->animations.find(this->currentState);

    if (it == this->animations.end() || it->second == nullptr)
      return nullptr;

    return it->second->getCurrentFrame();
  }
};

// 不出意外，此类未来将重构
class Entity2D {
protected:
  Transform2D transform;

  std::unique_ptr<Attribute> attribute;

public:
  virtual ~Entity2D() = default;

  virtual Attribute &getAttribute() = 0;
  virtual const Attribute &getAttribute() const = 0;

  virtual float getX() const = 0;
  virtual void setX(float x) = 0;

  virtual float getY() const = 0;
  virtual void setY(float y) = 0;

  virtual std::string getState() const = 0;
  virtual void setState(std::string state) = 0;

  virtual Body2D *getBody() = 0;

  virtual void update(float dt) = 0;

  virtual void draw(Paint &paint) = 0;

  Transform2D &getTransform() { return this->transform; }

  const Transform2D &getTransform() const { return this->transform; }
};

class SimpleEntity2D : public Entity2D {
protected:
  Body2D *body = new Body2D();

  EntityAnimationManager *animationManager = nullptr;

  std::string state = "idle";

public:
  SimpleEntity2D() { this->body->attachTransform(&this->transform); }

  Attribute &getAttribute() override;
  const Attribute &getAttribute() const override;

  float getX() const override;
  void setX(float x) override;

  float getY() const override;
  void setY(float y) override;

  std::string getState() const override;
  void setState(std::string state) override;

  Body2D *getBody() override;

  void draw(Paint &paint) override;
};

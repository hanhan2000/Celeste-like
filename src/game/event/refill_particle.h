#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::game {

class RefillParticleEvent : public event::Event {
public:
  enum class Kind { Glow, Regen, Shatter };

private:
  Kind kind;
  math::Vec2 position;
  bool twoDashes;
  float direction = 0.0f;

public:
  RefillParticleEvent(Kind kind, const math::Vec2 &position, bool twoDashes,
                      float direction = 0.0f)
      : kind(kind), position(position), twoDashes(twoDashes),
        direction(direction) {}

  Kind getKind() const { return this->kind; }
  const math::Vec2 &getPosition() const { return this->position; }
  bool isTwoDashes() const { return this->twoDashes; }
  float getDirection() const { return this->direction; }
};

} // namespace celeste::game

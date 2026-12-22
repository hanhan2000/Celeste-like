#pragma once

#include "game/particle/particle_type.h"

namespace celeste::game {

class TextureAtlas;

class ParticlePresets {
private:
  ParticleType dust;
  ParticleType fallDustB;
  ParticleType landDust;
  ParticleType dashA;
  ParticleType dashB;
  ParticleType wingsBurst;
  ParticleType refillShatter;
  ParticleType refillGlow;
  ParticleType refillRegen;
  ParticleType refillShatterTwo;
  ParticleType refillGlowTwo;
  ParticleType refillRegenTwo;
  ParticleType crumble;

public:
  bool load(const TextureAtlas &atlas);

  const ParticleType &getDust() const { return this->dust; }
  const ParticleType &getFallDustB() const { return this->fallDustB; }
  const ParticleType &getLandDust() const { return this->landDust; }
  const ParticleType &getDashA() const { return this->dashA; }
  const ParticleType &getDashB() const { return this->dashB; }
  const ParticleType &getWingsBurst() const { return this->wingsBurst; }
  const ParticleType &getRefillShatter() const { return this->refillShatter; }
  const ParticleType &getRefillGlow() const { return this->refillGlow; }
  const ParticleType &getRefillRegen() const { return this->refillRegen; }
  const ParticleType &getRefillShatterTwo() const {
    return this->refillShatterTwo;
  }
  const ParticleType &getRefillGlowTwo() const { return this->refillGlowTwo; }
  const ParticleType &getRefillRegenTwo() const { return this->refillRegenTwo; }
  const ParticleType &getCrumble() const { return this->crumble; }
};

} // namespace celeste::game

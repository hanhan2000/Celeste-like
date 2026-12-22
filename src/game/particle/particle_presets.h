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

public:
  bool load(const TextureAtlas &atlas);

  const ParticleType &getDust() const { return this->dust; }
  const ParticleType &getFallDustB() const { return this->fallDustB; }
  const ParticleType &getLandDust() const { return this->landDust; }
  const ParticleType &getDashA() const { return this->dashA; }
  const ParticleType &getDashB() const { return this->dashB; }
  const ParticleType &getWingsBurst() const { return this->wingsBurst; }
};

} // namespace celeste::game

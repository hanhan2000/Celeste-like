#pragma once

#include "game/particle/particle_type.h"

class SpriteAtlas;

class ParticleTypes {
private:
  ParticleType dust;
  ParticleType fallDustB;
  ParticleType landDust;

public:
  bool load(const SpriteAtlas &atlas);

  const ParticleType &getDust() const { return this->dust; }
  const ParticleType &getFallDustB() const { return this->fallDustB; }
  const ParticleType &getLandDust() const { return this->landDust; }
};

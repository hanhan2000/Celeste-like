#pragma once

#include "engine/service/service.h"
#include "game/particle/particle_type.h"

class TextureAtlas;

class ParticlePresets : public Service {
private:
  ParticleType dust;
  ParticleType fallDustB;
  ParticleType landDust;
  ParticleType dashA;
  ParticleType dashB;

  bool load(const TextureAtlas &atlas);

public:
  bool initialize(ServiceHost &host) override;

  const ParticleType &getDust() const { return this->dust; }
  const ParticleType &getFallDustB() const { return this->fallDustB; }
  const ParticleType &getLandDust() const { return this->landDust; }
  const ParticleType &getDashA() const { return this->dashA; }
  const ParticleType &getDashB() const { return this->dashB; }
};

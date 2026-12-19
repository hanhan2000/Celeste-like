#pragma once

#include "engine/particle/particle.h"
#include "game/particle/particle_type.h"

#include <memory>
#include <random>

class SpriteParticle : public Particle {
private:
  const ParticleType *type = nullptr;

  Subtexture frame;

  float startSize = 1.0f;

public:
  SpriteParticle(const ParticleType &type, const Subtexture &frame,
                 const Vec2 &position, const Vec2 &velocity, float size,
                 float lifetime);

  static std::unique_ptr<SpriteParticle> create(const ParticleType &type,
                                                const Vec2 &position,
                                                float direction,
                                                std::mt19937 &random);

  void update(float dt) override;
  void draw(Canvas2D &canvas, int depth) override;
};

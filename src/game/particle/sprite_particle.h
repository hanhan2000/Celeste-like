#pragma once

#include "engine/particle/particle.h"
#include "game/particle/particle_type.h"

#include <memory>
#include <random>

namespace celeste::game {

class SpriteParticle : public particle::Particle {
private:
  const ParticleType *type = nullptr;

  render::Subtexture frame;

  float startSize = 1.0f;
  float rotation = 0.0f;
  float spin = 0.0f;

public:
  SpriteParticle(const ParticleType &type, const render::Subtexture &frame,
                 const math::Vec2 &position, const math::Vec2 &velocity,
                 float size, float lifetime);

  static std::unique_ptr<SpriteParticle> create(const ParticleType &type,
                                                const math::Vec2 &position,
                                                float direction,
                                                std::mt19937 &random);

  void update(float dt) override;

  void draw(render::Canvas2D &canvas, int depth) override;
};

} // namespace celeste::game

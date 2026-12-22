#include "game/particle/sprite_particle.h"

#include "engine/render/canvas2d.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;

namespace {

float randomRange(std::mt19937 &random, float min, float max) {
  std::uniform_real_distribution<float> distribution(min, max);
  return distribution(random);
}

} // namespace

SpriteParticle::SpriteParticle(const ParticleType &type,
                               const Subtexture &frame, const Vec2 &position,
                               const Vec2 &velocity, float size, float lifetime)
    : type(&type), frame(frame), startSize(size) {
  this->position = position;
  this->previousPosition = position;
  this->velocity = velocity;
  this->lifetime = lifetime;
}

std::unique_ptr<SpriteParticle> SpriteParticle::create(const ParticleType &type,
                                                       const Vec2 &position,
                                                       float direction,
                                                       std::mt19937 &random) {
  if (type.frames.empty())
    return nullptr;

  std::uniform_int_distribution<std::size_t> frameIndex(0,
                                                        type.frames.size() - 1);
  const Subtexture &frame = type.frames[frameIndex(random)];

  const float angle = direction - type.directionRange * 0.5f +
                      randomRange(random, 0.0f, type.directionRange);
  const float speed = randomRange(random, type.speedMin, type.speedMax);
  const float lifetime = randomRange(random, type.lifeMin, type.lifeMax);
  const float size = type.size - type.sizeRange * 0.5f +
                     randomRange(random, 0.0f, type.sizeRange);
  const float rotation =
      type.rotationMode == ParticleType::RotationMode::Random
          ? randomRange(random, 0.0f, 6.28318530718f)
          : 0.0f;
  const float spinValue = randomRange(random, type.spinMin, type.spinMax);
  const float spin =
      type.spinFlippedChance && randomRange(random, 0.0f, 1.0f) < 0.5f
          ? -spinValue
          : spinValue;

  const Vec2 velocity{std::cos(angle) * speed, std::sin(angle) * speed};

  auto particle =
      std::make_unique<SpriteParticle>(type, frame, position, velocity, size,
                                       lifetime);
  particle->rotation = rotation;
  particle->spin = spin;
  return particle;
}

void SpriteParticle::update(float dt) {
  this->previousPosition = this->position;
  this->previousAge = this->age;

  this->age += dt;

  if (this->age >= this->lifetime) {
    this->kill();
    return;
  }

  this->position = this->position + this->velocity * dt;
  this->velocity = this->velocity + this->type->acceleration * dt;

  if (this->type->speedMultiplier != 1.0f)
    this->velocity = this->velocity * std::pow(this->type->speedMultiplier, dt);

  this->rotation += this->spin * dt;
}

void SpriteParticle::draw(Canvas2D &canvas, int depth) {
  if (this->frame.isEmpty())
    return;

  const float remainingLife = this->lifetime - this->renderAge;
  const float remaining = remainingLife / this->lifetime;
  float alpha = 1.0f;
  if (this->type->fadeMode == ParticleType::FadeMode::Late)
    alpha = std::min(1.0f, remaining / 0.25f);

  Color color = this->type->color;
  if (this->type->colorMode == ParticleType::ColorMode::Blink &&
      std::fmod(remainingLife, .2f) <= .1f)
    color = this->type->color2;

  float size = this->startSize;
  if (this->type->scaleOut) {
    const float inverse = 1.0f - remaining;
    size *= 1.0f - inverse * inverse * inverse;
  }

  canvas.push(this->renderPosition.getX(), this->renderPosition.getY(), size,
              size);
  if (this->rotation == 0.0f)
    canvas.draw(this->frame, -this->frame.getSourceWidth() * 0.5f,
                -this->frame.getSourceHeight() * 0.5f, color.withAlpha(alpha),
                depth);
  else
    canvas.drawRotated(this->frame, 0.0f, 0.0f, this->rotation,
                       color.withAlpha(alpha), depth);
  canvas.pop();
}

} // namespace celeste::game

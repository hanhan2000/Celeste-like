#include "game/effect/hires_snow.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/blend_mode.h"
#include "engine/render/canvas2d.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::render;

namespace {

constexpr int PARTICLE_COUNT = 50;
constexpr float SCREEN_WIDTH = 1920.0f;
constexpr float SCREEN_HEIGHT = 1080.0f;
constexpr float PARTICLE_MARGIN = 128.0f;
constexpr float OVERLAY_ALPHA = 0.45f;
constexpr float OVERLAY_SCROLL_X = 32.0f;
constexpr float OVERLAY_SCROLL_Y = 20.0f;
constexpr int SNOW_LAYER = 2;
constexpr float SNOW_MOVE_SCALE = 2500.0f;
constexpr float SNOW_MOVE_SCALE_RANGE = 2500.0f;
constexpr float SNOW_SWAY_SPEED = 100.0f;
constexpr float PARTICLE_ALPHA_SPEED = 1.0f;

constexpr const char *OVERLAY_PATH = "textures/title/overlay.png";
constexpr const char *SNOW_PATH = "textures/title/snow.png";

} // namespace

HiresSnow::HiresSnow() : random(0x5EED) {
  this->setTopLevel(true);
  this->setBlendMode(BlendMode::Additive);
  this->setLayer(SNOW_LAYER);

  this->particles.resize(PARTICLE_COUNT);
  for (Particle &particle : this->particles)
    this->resetParticle(particle);
}

float HiresSnow::nextFloat() {
  std::uniform_real_distribution<float> distribution(0.0f, 1.0f);
  return distribution(this->random);
}

float HiresSnow::nextRange(float min, float max) {
  return min + (max - min) * this->nextFloat();
}

void HiresSnow::resetParticle(Particle &particle) {
  float size = this->nextFloat();
  size = size * size * size * size;

  particle.scale = 0.05f + size * 0.75f;
  particle.speed =
      particle.scale *
      this->nextRange(SNOW_MOVE_SCALE, SNOW_MOVE_SCALE + SNOW_MOVE_SCALE_RANGE);
  particle.x = SCREEN_WIDTH + PARTICLE_MARGIN;
  particle.y = this->nextFloat() * SCREEN_HEIGHT;
  particle.sinPhase = this->nextFloat() * 6.2831853f;
  particle.rotation = this->nextFloat() * 6.2831853f;
  particle.alpha = 1.0f - size * 0.8f;
}

bool HiresSnow::open(AssetScope &assets) {
  this->overlay = assets.load<Texture>(OVERLAY_PATH);
  this->snow = assets.load<Texture>(SNOW_PATH);
  if (this->overlay == nullptr || this->snow == nullptr)
    return false;

  this->overlay->setWrap(true);
  this->overlay->setLinear(true);
  this->snow->setWrap(true);
  this->snow->setLinear(true);

  this->snowFrame =
      Subtexture(this->snow, static_cast<float>(this->snow->getWidth()),
                 static_cast<float>(this->snow->getHeight()),
                 static_cast<float>(this->snow->getWidth()),
                 static_cast<float>(this->snow->getHeight()));
  return true;
}

void HiresSnow::setParticleTarget(float target) {
  this->particleTarget = std::clamp(target, 0.0f, 1.0f);
}

void HiresSnow::update(double dt) {
  const float seconds = static_cast<float>(dt);

  if (this->particleAlpha < this->particleTarget)
    this->particleAlpha =
        std::min(this->particleTarget,
                 this->particleAlpha + PARTICLE_ALPHA_SPEED * seconds);
  else if (this->particleAlpha > this->particleTarget)
    this->particleAlpha =
        std::max(this->particleTarget,
                 this->particleAlpha - PARTICLE_ALPHA_SPEED * seconds);

  for (Particle &particle : this->particles) {
    particle.x -= particle.speed * seconds;
    particle.y += std::sin(particle.sinPhase) * SNOW_SWAY_SPEED * seconds;
    particle.sinPhase += seconds;

    if (particle.x < -PARTICLE_MARGIN ||
        particle.x > SCREEN_WIDTH + PARTICLE_MARGIN ||
        particle.y < -PARTICLE_MARGIN ||
        particle.y > SCREEN_HEIGHT + PARTICLE_MARGIN)
      this->resetParticle(particle);
  }

  this->timer += seconds;
}

void HiresSnow::draw(Canvas2D &canvas) {
  if (this->overlay == nullptr || this->snow == nullptr)
    return;

  if (this->particleAlpha > 0.0f) {
    for (const Particle &particle : this->particles) {
      const float alpha = particle.alpha * this->particleAlpha;
      if (alpha <= 0.0f)
        continue;

      canvas.push(particle.x, particle.y, particle.scale, particle.scale);
      canvas.drawRotated(this->snowFrame, 0.0f, 0.0f, particle.rotation,
                         Color{alpha, alpha, alpha, alpha}, 0);
      canvas.pop();
    }
  }

  const float offsetX = std::fmod(this->timer * OVERLAY_SCROLL_X, SCREEN_WIDTH);
  const float offsetY =
      std::fmod(this->timer * OVERLAY_SCROLL_Y, SCREEN_HEIGHT);
  const float u0 = -offsetX / SCREEN_WIDTH;
  const float v0 = -offsetY / SCREEN_HEIGHT;

  const Color overlayColor{OVERLAY_ALPHA, OVERLAY_ALPHA, OVERLAY_ALPHA,
                           OVERLAY_ALPHA};
  canvas.drawRegion(*this->overlay, 0.0f, 0.0f, SCREEN_WIDTH,
                    SCREEN_HEIGHT, u0, v0, u0 + 1.0f, v0 + 1.0f, overlayColor,
                    0);
}

} // namespace celeste::game

#include "game/scene/game/snow_backdrop.h"

#include "engine/render/canvas2d.h"
#include "game/scene/game/backdrop_context.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::render;

namespace {

constexpr int PARTICLE_COUNT = 60;
constexpr int COLOR_COUNT = 2;
constexpr float TILE_WIDTH = 320.0f;
constexpr float TILE_HEIGHT = 180.0f;
constexpr float SWAY_FACTOR = 0.2f;
constexpr float TWO_PI = 6.2831853f;
constexpr float VISIBLE_FADE_SPEED = 2.0f;
constexpr float FADE_CENTER_OFFSET = 160.0f;

constexpr Color FOREGROUND_COLORS[COLOR_COUNT] = {
    Color{1.0f, 1.0f, 1.0f, 1.0f},
    Color::fromHex(0x6495ED),
};
constexpr Color BACKGROUND_COLORS[COLOR_COUNT] = {
    Color{0.2f, 0.2f, 0.2f, 1.0f},
    Color{0.1f, 0.2f, 0.5f, 1.0f},
};

float wrapPosition(float value, float period) {
  value = std::fmod(value, period);
  if (value < 0.0f)
    value += period;

  return value;
}

float approach(float value, float target, float maxDelta) {
  if (value < target)
    return std::min(value + maxDelta, target);

  return std::max(value - maxDelta, target);
}

float clampedMap(float value, float fromMin, float fromMax, float toMin,
                 float toMax) {
  const float t =
      std::clamp((value - fromMin) / (fromMax - fromMin), 0.0f, 1.0f);
  return t * (toMax - toMin) + toMin;
}

float evaluateFadeX(const std::vector<BackdropFadeSegment> &segments,
                    float position) {
  float factor = 1.0f;

  for (const BackdropFadeSegment &segment : segments)
    factor *= clampedMap(position, segment.positionFrom, segment.positionTo,
                         segment.from, segment.to);

  return factor;
}

} // namespace

SnowBackdrop::SnowBackdrop(bool foreground, const BackdropSettings &settings)
    : colors(foreground ? FOREGROUND_COLORS : BACKGROUND_COLORS),
      speedMin(foreground ? 120.0f : 40.0f),
      speedMax(foreground ? 300.0f : 100.0f), settings(settings),
      random(foreground ? 0x5F70u : 0x5B60u) {
  this->particles.resize(PARTICLE_COUNT);
  for (Particle &particle : this->particles)
    this->resetParticle(particle);
}

float SnowBackdrop::nextFloat() {
  std::uniform_real_distribution<float> distribution(0.0f, 1.0f);
  return distribution(this->random);
}

float SnowBackdrop::nextRange(float min, float max) {
  return min + (max - min) * this->nextFloat();
}

void SnowBackdrop::resetParticle(Particle &particle) {
  std::uniform_int_distribution<int> colorDistribution(0, COLOR_COUNT - 1);

  particle.x = this->nextFloat() * TILE_WIDTH;
  particle.y = this->nextFloat() * TILE_HEIGHT;
  particle.color = colorDistribution(this->random);
  particle.speed = this->nextRange(this->speedMin, this->speedMax);
  particle.sinPhase = this->nextFloat() * TWO_PI;
}

bool SnowBackdrop::isSourceVisible(const BackdropContext &context) const {
  auto hasFlag = [&context](const std::string &flag) {
    return context.flags != nullptr && context.flags->contains(flag);
  };
  auto containsLevel = [&context](const std::vector<std::string> &levels) {
    for (const std::string &level : levels)
      if (std::string_view(level) == context.levelName)
        return true;

    return false;
  };

  if (!this->settings.onlyIfNotFlag.empty() &&
      hasFlag(this->settings.onlyIfNotFlag))
    return false;

  if (!this->settings.alsoIfFlag.empty() && hasFlag(this->settings.alsoIfFlag))
    return true;

  if (this->settings.dreaming.has_value() &&
      this->settings.dreaming.value() != context.dreaming)
    return false;

  if (!this->settings.onlyIfFlag.empty() &&
      !hasFlag(this->settings.onlyIfFlag))
    return false;

  if (this->settings.excludeFrom.has_value() &&
      containsLevel(this->settings.excludeFrom.value()))
    return false;

  if (this->settings.onlyIn.has_value() &&
      !containsLevel(this->settings.onlyIn.value()))
    return false;

  return true;
}

void SnowBackdrop::update(float dt, const BackdropContext &context) {
  const bool sourceVisible = this->isSourceVisible(context);

  if (context.transitioning) {
    if (this->settings.instantIn && sourceVisible)
      this->visible = true;
    if (this->settings.instantOut && !sourceVisible)
      this->visible = false;
  } else
    this->visible = sourceVisible;

  this->visibleFade = approach(this->visibleFade, sourceVisible ? 1.0f : 0.0f,
                               dt * VISIBLE_FADE_SPEED);
  if (!this->settings.fadeX.empty())
    this->linearFade = evaluateFadeX(
        this->settings.fadeX, context.cameraX + FADE_CENTER_OFFSET);

  for (Particle &particle : this->particles) {
    particle.x -= particle.speed * dt;
    particle.y +=
        std::sin(particle.sinPhase) * particle.speed * SWAY_FACTOR * dt;
    particle.sinPhase += dt;
  }
}

void SnowBackdrop::draw(Canvas2D &canvas, int depth) const {
  if (!this->visible || this->alpha <= 0.0f || this->visibleFade <= 0.0f ||
      this->linearFade <= 0.0f)
    return;

  const View2D &view = canvas.getView();
  if (view.size.getX() <= 0.0f || view.size.getY() <= 0.0f)
    return;

  const float factor = this->alpha * this->visibleFade * this->linearFade;
  const float cameraX = view.position.getX();
  const float cameraY = view.position.getY();

  for (const Particle &particle : this->particles) {
    const float x = wrapPosition(particle.x - cameraX, TILE_WIDTH);
    const float y = wrapPosition(particle.y - cameraY, TILE_HEIGHT);
    const Color &base = this->colors[particle.color];
    const Color color{base.r * factor, base.g * factor, base.b * factor,
                      base.a * factor};

    canvas.drawRect(std::floor(x), std::floor(y), 1.0f, 1.0f, color, depth);
  }
}

} // namespace celeste::game

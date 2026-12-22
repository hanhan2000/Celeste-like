#include "game/particle/particle_presets.h"

#include "game/asset/texture_atlas.h"

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;

bool ParticlePresets::load(const TextureAtlas &atlas) {
  const Subtexture *smoke0 = atlas.get("particles/smoke0");
  const Subtexture *smoke1 = atlas.get("particles/smoke1");
  const Subtexture *smoke2 = atlas.get("particles/smoke2");
  const Subtexture *smoke3 = atlas.get("particles/smoke3");
  const Subtexture *particle = atlas.get("util/particle");
  const Subtexture *feather = atlas.get("particles/feather");

  if (smoke0 == nullptr || smoke1 == nullptr || smoke2 == nullptr ||
      smoke3 == nullptr || particle == nullptr || feather == nullptr)
    return false;

  this->dust = ParticleType{};
  this->dust.frames = {*smoke0, *smoke1, *smoke2, *smoke3};
  this->dust.acceleration = Vec2{0.0f, 4.0f};
  this->dust.directionRange = 0.5f;
  this->dust.speedMin = 5.0f;
  this->dust.speedMax = 15.0f;
  this->dust.lifeMin = 0.3f;
  this->dust.lifeMax = 0.5f;
  this->dust.size = 0.7f;
  this->dust.sizeRange = 0.2f;
  this->dust.scaleOut = true;
  this->dust.fadeMode = ParticleType::FadeMode::None;

  this->fallDustB = ParticleType{};
  this->fallDustB.frames = {*particle};
  this->fallDustB.acceleration = Vec2{0.0f, 20.0f};
  this->fallDustB.speedMin = 5.0f;
  this->fallDustB.speedMax = 25.0f;
  this->fallDustB.lifeMin = 0.8f;
  this->fallDustB.lifeMax = 1.0f;
  this->fallDustB.fadeMode = ParticleType::FadeMode::Late;

  this->landDust = this->dust;
  this->landDust.directionRange = 0.17453292f;
  this->landDust.speedMin = 40.0f;
  this->landDust.speedMax = 50.0f;
  this->landDust.speedMultiplier = 0.6f;
  this->landDust.lifeMin = 0.6f;
  this->landDust.lifeMax = 0.8f;
  this->landDust.acceleration = Vec2{0.0f, -30.0f};

  this->dashA = ParticleType{};
  this->dashA.frames = {*particle};
  this->dashA.color = Color::fromHex(0x44B7FF);
  this->dashA.color2 = Color::fromHex(0x75C9FF);
  this->dashA.colorMode = ParticleType::ColorMode::Blink;
  this->dashA.fadeMode = ParticleType::FadeMode::Late;
  this->dashA.lifeMin = 1.0f;
  this->dashA.lifeMax = 1.8f;
  this->dashA.size = 1.0f;
  this->dashA.speedMin = 10.0f;
  this->dashA.speedMax = 20.0f;
  this->dashA.acceleration = Vec2{0.0f, 8.0f};
  this->dashA.directionRange = 1.0471976f;

  this->dashB = this->dashA;
  this->dashB.color = Color::fromHex(0xAC3232);
  this->dashB.color2 = Color::fromHex(0xE05959);

  this->wingsBurst = ParticleType{};
  this->wingsBurst.frames = {*feather};
  this->wingsBurst.color = Color::WHITE;
  this->wingsBurst.fadeMode = ParticleType::FadeMode::Late;
  this->wingsBurst.acceleration = Vec2{0.0f, 1.2f};
  this->wingsBurst.size = 0.5f;
  this->wingsBurst.sizeRange = 0.33333334f;
  this->wingsBurst.speedMin = 12.0f;
  this->wingsBurst.speedMax = 36.0f;
  this->wingsBurst.speedMultiplier = 0.98f;
  this->wingsBurst.directionRange = 2.7925267f;
  this->wingsBurst.lifeMin = 0.3f;
  this->wingsBurst.lifeMax = 1.0f;
  this->wingsBurst.rotationMode = ParticleType::RotationMode::Random;

  return true;
}

} // namespace celeste::game

#include "game/listener/particle_listener.h"

#include "engine/event/event_manager.h"
#include "engine/particle/particle_manager.h"
#include "game/event/bridge_support_break.h"
#include "game/event/crumble_block_dust.h"
#include "game/event/player_dash_particle.h"
#include "game/event/entity_land.h"
#include "game/event/player_wall_slide.h"
#include "game/event/refill_particle.h"
#include "game/event/snow_wall_fall.h"
#include "game/event/snow_wall_land.h"
#include "game/event/strawberry_wings_burst.h"
#include "game/particle/particle_presets.h"
#include "game/particle/sprite_particle.h"
#include "game/render/depth.h"

#include <cmath>
#include <numbers>
#include <random>

namespace celeste::game {

using namespace celeste::event;
using namespace celeste::math;
using namespace celeste::particle;

namespace {

constexpr float LAND_DUST_MIN_SPEED = 80.0f;
constexpr int LAND_DUST_COUNT = 8;
constexpr float LAND_DUST_SPREAD = 4.0f;

constexpr float WALL_SLIDE_DUST_OFFSET_X = 5.0f;
constexpr float WALL_SLIDE_DUST_OFFSET_Y = 4.0f;
constexpr float WALL_SLIDE_DUST_SPREAD = 4.0f;

constexpr float SNOW_WALL_DUST_SPREAD = 4.0f;

constexpr float BRIDGE_DUST_SPREAD = 4.0f;
constexpr int BRIDGE_DUST_COUNT = 8;

constexpr float WINGS_BURST_OFFSET_X = 8.0f;
constexpr float WINGS_BURST_RANGE_X = 4.0f;
constexpr float WINGS_BURST_RANGE_Y = 2.0f;
constexpr int WINGS_BURST_COUNT = 8;

constexpr float REFILL_GLOW_SPREAD = 5.0f;
constexpr float REFILL_REGEN_SPREAD = 2.0f;
constexpr float REFILL_SHATTER_SPREAD = 4.0f;
constexpr int REFILL_REGEN_COUNT = 16;
constexpr int REFILL_SHATTER_COUNT = 5;

constexpr float CRUMBLE_DUST_SPREAD = 3.0f;

} // namespace

ParticleListener::ParticleListener(ParticleManager &particles,
                                   ParticlePresets &presets,
                                   std::mt19937 &random)
    : particles(particles), presets(presets), random(random) {}

void ParticleListener::subscribe(EventManager &events) {
  this->subscriptions.clear();
  this->subscriptions.push_back(events.subscribe<EntityLandEvent>(
      [this](const EntityLandEvent &event) { this->onEntityLand(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerDashParticleEvent>(
      [this](const PlayerDashParticleEvent &event) {
        this->onPlayerDashParticle(event);
      }));
  this->subscriptions.push_back(events.subscribe<PlayerWallSlideEvent>(
      [this](const PlayerWallSlideEvent &event) {
        this->onPlayerWallSlide(event);
      }));
  this->subscriptions.push_back(events.subscribe<SnowWallFallEvent>(
      [this](const SnowWallFallEvent &event) { this->onSnowWallFall(event); }));
  this->subscriptions.push_back(events.subscribe<SnowWallLandEvent>(
      [this](const SnowWallLandEvent &event) {
        this->onSnowWallLand(event);
      }));
  this->subscriptions.push_back(events.subscribe<BridgeSupportBreakEvent>(
      [this](const BridgeSupportBreakEvent &event) {
        this->onBridgeSupportBreak(event);
      }));
  this->subscriptions.push_back(events.subscribe<StrawberryWingsBurstEvent>(
      [this](const StrawberryWingsBurstEvent &event) {
        this->onStrawberryWingsBurst(event);
      }));
  this->subscriptions.push_back(events.subscribe<RefillParticleEvent>(
      [this](const RefillParticleEvent &event) {
        this->onRefillParticle(event);
      }));
  this->subscriptions.push_back(events.subscribe<CrumbleBlockDustEvent>(
      [this](const CrumbleBlockDustEvent &event) {
        this->onCrumbleBlockDust(event);
      }));
}

void ParticleListener::onCrumbleBlockDust(
    const CrumbleBlockDustEvent &event) {
  const float direction = std::numbers::pi_v<float> * 0.5f;
  std::uniform_real_distribution<float> spread(-CRUMBLE_DUST_SPREAD,
                                               CRUMBLE_DUST_SPREAD);

  for (const Vec2 &base : event.getPositions()) {
    for (int i = 0; i < 2; i++) {
      const Vec2 position{base.getX() + spread(this->random),
                          base.getY() + spread(this->random)};
      this->particles.add(
          static_cast<int>(GameDepth::FrontParticles),
          SpriteParticle::create(this->presets.getCrumble(), position,
                                 direction, this->random));
    }
  }
}

void ParticleListener::onStrawberryWingsBurst(
    const StrawberryWingsBurstEvent &event) {
  const Vec2 &position = event.getPosition();
  const float direction = -std::numbers::pi_v<float> * 0.5f;
  std::uniform_real_distribution<float> spreadX(-WINGS_BURST_RANGE_X,
                                                WINGS_BURST_RANGE_X);
  std::uniform_real_distribution<float> spreadY(-WINGS_BURST_RANGE_Y,
                                                WINGS_BURST_RANGE_Y);

  for (int side : {-1, 1}) {
    for (int i = 0; i < WINGS_BURST_COUNT; i++) {
      const Vec2 emitPosition{
          position.getX() + side * WINGS_BURST_OFFSET_X + spreadX(this->random),
          position.getY() + spreadY(this->random)};
      this->particles.add(
          static_cast<int>(GameDepth::FrontParticles),
          SpriteParticle::create(this->presets.getWingsBurst(), emitPosition,
                                 direction, this->random));
    }
  }
}

void ParticleListener::onEntityLand(const EntityLandEvent &event) {
  if (event.getSpeed() < LAND_DUST_MIN_SPEED)
    return;

  const Vec2 &foot = event.getFoot();
  const float direction = -std::numbers::pi_v<float> * 0.5f;
  std::uniform_real_distribution<float> spread(-LAND_DUST_SPREAD,
                                               LAND_DUST_SPREAD);

  for (int i = 0; i < LAND_DUST_COUNT; i++) {
    const Vec2 position{foot.getX() + spread(this->random), foot.getY()};

    this->particles.add(static_cast<int>(GameDepth::FrontParticles),
                        SpriteParticle::create(this->presets.getDust(),
                                               position, direction,
                                               this->random));
  }
}

void ParticleListener::onPlayerDashParticle(
    const PlayerDashParticleEvent &event) {
  const ParticleType &type =
      event.isDashB() ? this->presets.getDashB() : this->presets.getDashA();

  std::uniform_real_distribution<float> spread(-2.0f, 2.0f);
  const Vec2 position{event.getCenter().getX() + spread(this->random),
                      event.getCenter().getY() + spread(this->random)};
  const Vec2 &direction = event.getDirection();

  this->particles.add(
      static_cast<int>(GameDepth::ForegroundParticles),
      SpriteParticle::create(type, position,
                             std::atan2(direction.getY(), direction.getX()),
                             this->random));
}

void ParticleListener::onPlayerWallSlide(const PlayerWallSlideEvent &event) {
  const float wallDir = static_cast<float>(event.getWallDir());
  const Vec2 at = event.getCenter() + Vec2{wallDir * WALL_SLIDE_DUST_OFFSET_X,
                                           WALL_SLIDE_DUST_OFFSET_Y};
  std::uniform_real_distribution<float> spread(-WALL_SLIDE_DUST_SPREAD,
                                               WALL_SLIDE_DUST_SPREAD);
  const Vec2 position{at.getX() + spread(this->random), at.getY()};

  this->particles.add(static_cast<int>(GameDepth::FrontParticles),
                      SpriteParticle::create(this->presets.getDust(), position,
                                             -std::numbers::pi_v<float> * 0.5f,
                                             this->random));
}

void ParticleListener::onSnowWallFall(const SnowWallFallEvent &event) {
  const Vec2 &position = event.getPosition();
  const Vec2 &size = event.getSize();
  const float direction = std::numbers::pi_v<float> * 0.5f;
  std::uniform_real_distribution<float> offset(-SNOW_WALL_DUST_SPREAD,
                                               SNOW_WALL_DUST_SPREAD);

  for (float x = 2.0f; x < size.getX(); x += 4.0f) {
    const Vec2 base{position.getX() + x, position.getY()};

    for (int i = 0; i < 2; i++) {
      const Vec2 dustPosition{base.getX() + offset(this->random),
                              base.getY() + offset(this->random)};
      this->particles.add(static_cast<int>(GameDepth::FrontParticles),
                          SpriteParticle::create(this->presets.getDust(),
                                                 dustPosition, direction,
                                                 this->random));

      const Vec2 fallPosition{base.getX() + offset(this->random),
                              base.getY() + offset(this->random)};
      this->particles.add(static_cast<int>(GameDepth::FrontParticles),
                          SpriteParticle::create(this->presets.getFallDustB(),
                                                 fallPosition, direction,
                                                 this->random));
    }
  }
}

void ParticleListener::onSnowWallLand(const SnowWallLandEvent &event) {
  const Vec2 &position = event.getPosition();
  const Vec2 &size = event.getSize();
  const float bottom = position.getY() + size.getY();
  const float direction = -std::numbers::pi_v<float> * 0.5f;
  std::uniform_real_distribution<float> offset(-SNOW_WALL_DUST_SPREAD,
                                               SNOW_WALL_DUST_SPREAD);

  for (float x = 0.0f; x <= size.getX(); x += 4.0f) {
    const Vec2 base{position.getX() + x, bottom};

    const Vec2 dustPosition{base.getX() + offset(this->random),
                            base.getY() + offset(this->random)};
    this->particles.add(static_cast<int>(GameDepth::ForegroundParticles),
                        SpriteParticle::create(this->presets.getDust(),
                                               dustPosition, direction,
                                               this->random));

    const float landDirection =
        x < size.getX() * 0.5f ? std::numbers::pi_v<float> : 0.0f;
    const Vec2 landPosition{base.getX() + offset(this->random),
                            base.getY() + offset(this->random)};
    this->particles.add(static_cast<int>(GameDepth::ForegroundParticles),
                        SpriteParticle::create(this->presets.getLandDust(),
                                               landPosition, landDirection,
                                               this->random));
  }
}

void ParticleListener::onBridgeSupportBreak(
    const BridgeSupportBreakEvent &event) {
  const Vec2 &position = event.getPosition();
  const float direction = -std::numbers::pi_v<float> * 0.5f;
  constexpr float DUST_OFFSETS[] = {16.0f, 28.0f, 40.0f};
  std::uniform_real_distribution<float> spread(-BRIDGE_DUST_SPREAD,
                                               BRIDGE_DUST_SPREAD);

  for (float offset : DUST_OFFSETS) {
    for (int i = 0; i < BRIDGE_DUST_COUNT; i++) {
      const Vec2 dustPosition{position.getX() + 8.0f + spread(this->random),
                              position.getY() + offset};
      this->particles.add(
          static_cast<int>(GameDepth::ForegroundParticles),
          SpriteParticle::create(this->presets.getDust(), dustPosition,
                                 direction, this->random));
    }
  }
}

void ParticleListener::onRefillParticle(const RefillParticleEvent &event) {
  const Vec2 &position = event.getPosition();
  const bool twoDashes = event.isTwoDashes();

  if (event.getKind() == RefillParticleEvent::Kind::Glow) {
    std::uniform_real_distribution<float> spread(-REFILL_GLOW_SPREAD,
                                                 REFILL_GLOW_SPREAD);
    const Vec2 particlePosition{position.getX() + spread(this->random),
                                position.getY() + spread(this->random)};
    this->particles.add(
        static_cast<int>(GameDepth::ForegroundParticles),
        SpriteParticle::create(
            twoDashes ? this->presets.getRefillGlowTwo()
                      : this->presets.getRefillGlow(),
            particlePosition, 0.0f, this->random));
    return;
  }

  if (event.getKind() == RefillParticleEvent::Kind::Regen) {
    std::uniform_real_distribution<float> spread(-REFILL_REGEN_SPREAD,
                                                 REFILL_REGEN_SPREAD);
    for (int i = 0; i < REFILL_REGEN_COUNT; i++) {
      const Vec2 particlePosition{position.getX() + spread(this->random),
                                  position.getY() + spread(this->random)};
      this->particles.add(
          static_cast<int>(GameDepth::ForegroundParticles),
          SpriteParticle::create(
              twoDashes ? this->presets.getRefillRegenTwo()
                        : this->presets.getRefillRegen(),
              particlePosition, 0.0f, this->random));
    }
    return;
  }

  const float direction = event.getDirection();
  std::uniform_real_distribution<float> spread(-REFILL_SHATTER_SPREAD,
                                               REFILL_SHATTER_SPREAD);
  const float halfTurn = std::numbers::pi_v<float> * 0.5f;
  for (const float side : {-halfTurn, halfTurn}) {
    for (int i = 0; i < REFILL_SHATTER_COUNT; i++) {
      const Vec2 particlePosition{position.getX() + spread(this->random),
                                  position.getY() + spread(this->random)};
      this->particles.add(
          static_cast<int>(GameDepth::ForegroundParticles),
          SpriteParticle::create(
              twoDashes ? this->presets.getRefillShatterTwo()
                        : this->presets.getRefillShatter(),
              particlePosition, direction + side, this->random));
    }
  }
}

} // namespace celeste::game

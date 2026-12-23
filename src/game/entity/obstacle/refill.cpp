#include "game/entity/obstacle/refill.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/physics/body2d.h"
#include "engine/render/camera_shake.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/player/player.h"
#include "game/event/refill_particle.h"
#include "game/map/room.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *REFILL_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *REFILL_TOUCH_SOUND =
    "audio/sfx/general/diamond_touch.ogg";
constexpr const char *REFILL_RETURN_SOUND =
    "audio/sfx/general/diamond_return.ogg";
constexpr const char *REFILL_PINK_TOUCH_SOUND =
    "audio/sfx/general/pinkdiamond_touch.ogg";
constexpr const char *REFILL_PINK_RETURN_SOUND =
    "audio/sfx/general/pinkdiamond_return.ogg";

constexpr float REFILL_RESPAWN_SECONDS = 2.5f;
constexpr float REFILL_SHATTER_DELAY = 0.05f;
constexpr float REFILL_SHAKE_SECONDS = 0.3f;
constexpr float REFILL_IDLE_FRAME_DELAY = 0.1f;
constexpr float REFILL_FLASH_FRAME_DELAY = 0.05f;
constexpr float REFILL_FLASH_INTERVAL = 2.0f;
constexpr float REFILL_GLOW_INTERVAL = 0.1f;
constexpr float REFILL_SINE_FREQUENCY = 0.6f;
constexpr float REFILL_SINE_WRAP = 25.132742f;
constexpr float REFILL_WIGGLE_DURATION = 1.0f;
constexpr float REFILL_WIGGLE_FREQUENCY = 4.0f;
constexpr float REFILL_WIGGLE_SCALE = 0.2f;
constexpr float REFILL_LIGHT_FADE_SPEED = 4.0f;
constexpr float REFILL_LIGHT_START_RADIUS = 16.0f;
constexpr float REFILL_LIGHT_END_RADIUS = 48.0f;
constexpr float REFILL_BLOOM_ALPHA = 0.8f;
constexpr float REFILL_BLOOM_RADIUS = 16.0f;
constexpr int REFILL_DEPTH = -100;
constexpr int REFILL_HIDDEN_DEPTH = 8999;

std::mt19937 makeRandom(const Vec2 &position) {
  const std::size_t x = std::hash<float>{}(position.getX());
  const std::size_t y = std::hash<float>{}(position.getY());
  return std::mt19937(static_cast<std::uint32_t>(x ^ (y << 1)));
}

void emitParticleEvent(Scene *scene, RefillParticleEvent::Kind kind,
                       const Vec2 &position, bool twoDashes,
                       float direction = 0.0f) {
  if (scene == nullptr)
    return;
  event::EventManager *events = scene->getService<event::EventManager>();
  if (events != nullptr)
    events->emit(RefillParticleEvent(kind, position, twoDashes, direction));
}

} // namespace

Refill::Refill(Room &room, const Vec2 &position, bool twoDashes, bool oneUse,
               const TextureAtlas &atlas)
    : room(room), position(position), twoDashes(twoDashes), oneUse(oneUse),
      random(makeRandom(position)) {
  this->getTransform().setPosition(position);

  const std::string prefix =
      twoDashes ? "objects/refillTwo/" : "objects/refill/";
  const int idleCount = twoDashes ? 13 : 5;
  for (int i = 0; i < idleCount; ++i) {
    const Subtexture *frame =
        atlas.get(prefix + "idle" + (i < 10 ? "0" : "") + std::to_string(i));
    if (frame != nullptr)
      this->idleFrames.push_back(*frame);
  }
  for (int i = 0; i < 6; ++i) {
    const Subtexture *frame =
        atlas.get(prefix + "flash" + (i < 10 ? "0" : "") + std::to_string(i));
    if (frame != nullptr)
      this->flashFrames.push_back(*frame);
  }
  const Subtexture *outline = atlas.get(prefix + "outline");
  if (outline != nullptr)
    this->outlineFrame = *outline;

  this->wiggler.configure(REFILL_WIGGLE_DURATION, REFILL_WIGGLE_FREQUENCY);
  this->sineCounter = std::uniform_real_distribution<float>(
      0.0f, 6.2831855f * 2.0f)(this->random);
  this->flashTimer = REFILL_FLASH_INTERVAL;
  this->glowTimer = REFILL_GLOW_INTERVAL;
}

void Refill::spawn(Room &room, const EntityData &data) {
  TextureAtlas *atlas =
      room.getScene().getAssets().load<TextureAtlas>(REFILL_ATLAS);
  if (atlas == nullptr)
    return;

  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  Refill &refill =
      room.spawn<Refill>(room, position, data.getBool("twoDash"),
                          data.getBool("oneUse"), *atlas);
  refill.setOrder(room.getRenderOrder() + 9000);
}

bool Refill::hits(const Player &player) const {
  const AABB2D bounds = player.getBody()->getBounds();
  return bounds.min.getX() < this->position.getX() + 8.0f &&
         bounds.max.getX() > this->position.getX() - 8.0f &&
         bounds.min.getY() < this->position.getY() + 8.0f &&
         bounds.max.getY() > this->position.getY() - 8.0f;
}

void Refill::checkTrigger(Player &player) {
  if (this->hidden || player.isDead() || !this->hits(player))
    return;

  if (!player.useRefill(this->twoDashes))
    return;

  const Vec2 &speed = player.getController().getVelocity();
  this->shatterDirection = std::atan2(speed.getY(), speed.getX());
  this->hidden = true;
  this->respawnTimer = REFILL_RESPAWN_SECONDS;
  this->shatterTimer = REFILL_SHATTER_DELAY;
  this->flashVisible = false;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  playSfx(*scene,
          this->twoDashes ? REFILL_PINK_TOUCH_SOUND : REFILL_TOUCH_SOUND);

  auto &views = scene->getViews();
  if (views.empty())
    return;

  CameraShake *shake =
      views.front().cameraEffects.get<CameraShake>();
  if (shake != nullptr)
    shake->shake(REFILL_SHAKE_SECONDS);
}

void Refill::respawn() {
  if (!this->hidden)
    return;

  this->hidden = false;
  this->respawnTimer = 0.0f;
  this->glowTimer = REFILL_GLOW_INTERVAL;
  this->wiggler.start();

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  playSfx(*scene,
          this->twoDashes ? REFILL_PINK_RETURN_SOUND : REFILL_RETURN_SOUND);
  emitParticleEvent(scene, RefillParticleEvent::Kind::Regen, this->position,
                    this->twoDashes);
}

void Refill::update(float dt) {
  this->time += dt;
  this->wiggler.update(dt);
  this->sineCounter =
      std::fmod(this->sineCounter + 6.2831855f * REFILL_SINE_FREQUENCY * dt,
                REFILL_SINE_WRAP);

  if (this->shatterTimer > 0.0f) {
    this->shatterTimer -= dt;
    if (this->shatterTimer <= 0.0f) {
      this->shatterTimer = 0.0f;
      emitParticleEvent(this->getScene(), RefillParticleEvent::Kind::Shatter,
                        this->position, this->twoDashes,
                        this->shatterDirection);
      if (this->oneUse) {
        this->room.despawn(*this);
        return;
      }
    }
  }

  if (this->respawnTimer > 0.0f) {
    this->respawnTimer -= dt;
    if (this->respawnTimer <= 0.0f)
      this->respawn();
  } else {
    this->glowTimer -= dt;
    if (this->glowTimer <= 0.0f) {
      this->glowTimer += REFILL_GLOW_INTERVAL;
      emitParticleEvent(this->getScene(), RefillParticleEvent::Kind::Glow,
                        this->position, this->twoDashes);
    }
  }

  if (!this->hidden) {
    this->flashTimer -= dt;
    if (this->flashTimer <= 0.0f) {
      this->flashTimer += REFILL_FLASH_INTERVAL;
      this->flashVisible = true;
      this->flashTime = 0.0f;
    }
    if (this->flashVisible) {
      this->flashTime += dt;
      if (this->flashTime >=
          REFILL_FLASH_FRAME_DELAY *
              static_cast<float>(this->flashFrames.size()))
        this->flashVisible = false;
    }
  }

  const float targetAlpha = this->hidden ? 0.0f : 1.0f;
  const float step = REFILL_LIGHT_FADE_SPEED * dt;
  if (this->lightAlpha < targetAlpha)
    this->lightAlpha = std::min(this->lightAlpha + step, targetAlpha);
  else if (this->lightAlpha > targetAlpha)
    this->lightAlpha = std::max(this->lightAlpha - step, targetAlpha);
}

float Refill::bobOffset() const {
  return std::sin(this->sineCounter) * 2.0f;
}

bool Refill::getLight(LightSource &light) const {
  light.position = this->position;
  light.color = Color::WHITE;
  light.intensity = this->lightAlpha;
  light.startRadius = REFILL_LIGHT_START_RADIUS;
  light.endRadius = REFILL_LIGHT_END_RADIUS;
  return true;
}

bool Refill::getBloom(BloomSource &bloom) const {
  bloom.position = {this->position.getX(),
                    this->position.getY() + this->bobOffset()};
  bloom.alpha = this->lightAlpha * REFILL_BLOOM_ALPHA;
  bloom.radius = REFILL_BLOOM_RADIUS;
  return true;
}

void Refill::draw(Canvas2D &canvas) {
  if (this->hidden) {
    if (this->oneUse || this->outlineFrame.isEmpty())
      return;
    canvas.draw(this->outlineFrame,
                this->position.getX() -
                    this->outlineFrame.getSourceWidth() * 0.5f,
                this->position.getY() -
                    this->outlineFrame.getSourceHeight() * 0.5f,
                Color::WHITE, REFILL_HIDDEN_DEPTH);
    return;
  }

  if (this->idleFrames.empty())
    return;

  const Subtexture &idle =
      this->idleFrames[static_cast<std::size_t>(
                           this->time / REFILL_IDLE_FRAME_DELAY) %
                       this->idleFrames.size()];
  const float scale = 1.0f + this->wiggler.getValue() * REFILL_WIGGLE_SCALE;
  const float centerX = this->position.getX();
  const float centerY = this->position.getY() + this->bobOffset();
  if (scale != 1.0f)
    canvas.push(centerX, centerY, scale, scale);

  const float originX = scale != 1.0f ? 0.0f : centerX;
  const float originY = scale != 1.0f ? 0.0f : centerY;
  const float drawX = originX - idle.getSourceWidth() * 0.5f;
  const float drawY = originY - idle.getSourceHeight() * 0.5f;

  const Color outlineColor = Color::fromHex(0x000000);
  for (int i = -1; i <= 1; ++i)
    for (int j = -1; j <= 1; ++j)
      if (i != 0 || j != 0)
        canvas.draw(idle, drawX + static_cast<float>(i),
                    drawY + static_cast<float>(j), outlineColor, REFILL_DEPTH);
  canvas.draw(idle, drawX, drawY, Color::WHITE, REFILL_DEPTH);

  if (this->flashVisible && !this->flashFrames.empty()) {
    const std::size_t flashIndex = std::min(
        static_cast<std::size_t>(this->flashTime / REFILL_FLASH_FRAME_DELAY),
        this->flashFrames.size() - 1);
    const Subtexture &flash = this->flashFrames[flashIndex];
    canvas.draw(flash, originX - flash.getSourceWidth() * 0.5f,
                originY - flash.getSourceHeight() * 0.5f, Color::WHITE,
                REFILL_DEPTH);
  }

  if (scale != 1.0f)
    canvas.pop();
}

} // namespace celeste::game

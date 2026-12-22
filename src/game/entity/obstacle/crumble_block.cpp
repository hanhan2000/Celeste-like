#include "game/entity/obstacle/crumble_block.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/player.h"
#include "game/event/crumble_block_dust.h"
#include "game/map/room.h"
#include "game/physics_layers.h"
#include "game/render/depth.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <random>
#include <utility>
#include <vector>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *CRUMBLE_ATLAS = "atlases/Gameplay0/index.json";
constexpr float TILE_SIZE = 8.0f;
constexpr float SHAKE_DURATION_TOP = 0.6f;
constexpr float SHAKE_DURATION_CLIMB = 1.0f;
constexpr float SHAKE_SAMPLE_SECONDS = 0.05f;
constexpr float DUST_INTERVAL = 0.2f;
constexpr float WAIT_TOP_SECONDS = 0.4f;
constexpr float CRUMBLE_WAIT_SECONDS = 2.0f;
constexpr float OUTLINE_FADE_SECONDS = 0.5f;
constexpr float FALL_DURATION = 0.4f;
constexpr float RESTORE_DURATION = 0.25f;
constexpr float FALL_DELAY = 0.05f;
constexpr std::array<int, 5> SHAKE_OFFSETS{-1, -1, 0, 1, 1};

constexpr const char *DISINTEGRATE_PATHS[] = {
    "audio/sfx/general/platform_disintegrate_01.ogg",
    "audio/sfx/general/platform_disintegrate_02.ogg",
    "audio/sfx/general/platform_disintegrate_03.ogg",
    "audio/sfx/general/platform_disintegrate_04.ogg",
    "audio/sfx/general/platform_disintegrate_05.ogg",
};
constexpr const char *RETURN_PATHS[] = {
    "audio/sfx/general/platform_return_01.ogg",
    "audio/sfx/general/platform_return_02.ogg",
    "audio/sfx/general/platform_return_03.ogg",
    "audio/sfx/general/platform_return_04.ogg",
    "audio/sfx/general/platform_return_05.ogg",
    "audio/sfx/general/platform_return_06.ogg",
    "audio/sfx/general/platform_return_07.ogg",
};

float cubeIn(float t) { return t * t * t; }

float cubeOut(float t) { return 1.0f - cubeIn(1.0f - t); }

float cubeInOut(float t) {
  if (t > 0.5f)
    return cubeOut(t * 2.0f - 1.0f) * 0.5f + 0.5f;
  return cubeIn(t * 2.0f) * 0.5f;
}

float bounceOut(float t) {
  if (t < 0.36363637f)
    return 7.5625f * t * t;
  if (t < 0.72727275f)
    return 7.5625f * (t - 0.54545456f) * (t - 0.54545456f) + 0.75f;
  if (t < 0.90909094f)
    return 7.5625f * (t - 0.8181818f) * (t - 0.8181818f) + 0.9375f;
  return 7.5625f * (t - 0.95454544f) * (t - 0.95454544f) + 0.984375f;
}

} // namespace

CrumbleBlock::CrumbleBlock(Room &room, const Vec2 &position, float width,
                           const TextureAtlas &atlas)
    : room(&room) {
  this->body->addBoxColliderFromTopLeft({width, TILE_SIZE});
  this->body->setMode(BodyMode::Kinematic);
  this->body->getFilter() =
      CollisionFilter{LayerObstacle, LayerWorld | LayerPlayer};
  this->body->setPosition(position);

  const Subtexture *base = atlas.get("objects/crumbleBlock/default");
  const Subtexture *outline = atlas.get("objects/crumbleBlock/outline");
  if (base == nullptr || outline == nullptr)
    return;

  const int count =
      std::max(1, static_cast<int>(std::lround(width / TILE_SIZE)));
  this->tiles.reserve(static_cast<std::size_t>(count));
  this->fallOrder.reserve(static_cast<std::size_t>(count));
  this->outlineFrames.reserve(static_cast<std::size_t>(count));

  for (int i = 0; i < count; i++) {
    const float localX = static_cast<float>(i) * TILE_SIZE;
    const int variant =
        static_cast<int>((std::abs(position.getX()) + localX) / TILE_SIZE) % 4;

    Tile tile;
    tile.frame = Subtexture(
        base->getTexture(), TILE_SIZE, TILE_SIZE, TILE_SIZE, TILE_SIZE,
        base->getX() + static_cast<float>(variant) * TILE_SIZE, base->getY());
    tile.position = {localX, 0.0f};
    this->tiles.push_back(tile);
    this->fallOrder.push_back(i);

    int column = 0;
    if (count == 1)
      column = 3;
    else if (i == count - 1)
      column = 2;
    else if (i > 0)
      column = 1;

    const float outlineHeight = outline->getHeight();
    this->outlineFrames.emplace_back(
        outline->getTexture(), TILE_SIZE, outline->getSourceHeight(),
        TILE_SIZE, outlineHeight,
        outline->getX() + static_cast<float>(column) * TILE_SIZE,
        outline->getY());
  }

  std::shuffle(this->fallOrder.begin(), this->fallOrder.end(), this->random);
}

void CrumbleBlock::spawn(Room &room, const EntityData &data) {
  TextureAtlas *atlas =
      room.getScene().getAssets().load<TextureAtlas>(CRUMBLE_ATLAS);
  if (atlas == nullptr)
    return;

  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  CrumbleBlock &block =
      room.spawn<CrumbleBlock>(room, position, data.width, *atlas);
  block.setOrder(room.getRenderOrder() + 9000);
}

const Body2D *CrumbleBlock::getSolidBody() const { return this->body.get(); }

void CrumbleBlock::checkTrigger(Player &player) { this->player = &player; }

bool CrumbleBlock::hasPlayerOnTop(const Player &player) const {
  const AABB2D block = this->body->getBounds();
  const AABB2D bounds = player.getBody()->getBounds();
  return std::fabs(bounds.max.getY() - block.min.getY()) <= 1.0f &&
         bounds.max.getX() > block.min.getX() &&
         bounds.min.getX() < block.max.getX();
}

bool CrumbleBlock::hasPlayerClimbing(const Player &player) const {
  if (!player.isClimbing())
    return false;

  const AABB2D block = this->body->getBounds();
  const AABB2D bounds = player.getBody()->getBounds();
  if (bounds.max.getY() <= block.min.getY() ||
      bounds.min.getY() >= block.max.getY())
    return false;

  const Direction facing = player.getDirection();
  if (facing == Direction::LEFT)
    return std::fabs(bounds.min.getX() - block.max.getX()) <= 1.0f;
  if (facing == Direction::RIGHT)
    return std::fabs(bounds.max.getX() - block.min.getX()) <= 1.0f;
  return false;
}

bool CrumbleBlock::overlapsBlocker() const {
  if (this->room == nullptr)
    return false;

  const AABB2D bounds = this->body->getBounds();
  if (this->player != nullptr &&
      this->player->getBody()->getBounds().overlaps(bounds))
    return true;

  const int minCol =
      static_cast<int>(std::floor(bounds.min.getX() / TILE_SIZE));
  const int maxCol = static_cast<int>(
      std::floor((bounds.max.getX() - 0.001f) / TILE_SIZE));
  const int minRow =
      static_cast<int>(std::floor(bounds.min.getY() / TILE_SIZE));
  const int maxRow = static_cast<int>(
      std::floor((bounds.max.getY() - 0.001f) / TILE_SIZE));
  for (int row = minRow; row <= maxRow; row++) {
    for (int col = minCol; col <= maxCol; col++) {
      if (this->room->isSolidAt(col * 8, row * 8))
        return true;
    }
  }

  for (Platform *platform : this->room->getEntities<Platform>()) {
    if (platform == this)
      continue;

    const Body2D *body = platform->getSolidBody();
    if (body == nullptr || !body->isEnabled())
      continue;

    if (bounds.overlaps(body->getBounds()))
      return true;
  }

  return false;
}

void CrumbleBlock::playDisintegrate() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  std::uniform_int_distribution<std::size_t> distribution(
      0, std::size(DISINTEGRATE_PATHS) - 1);
  playSfx(*scene, DISINTEGRATE_PATHS[distribution(this->random)]);
}

void CrumbleBlock::playReturn() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  std::uniform_int_distribution<std::size_t> distribution(
      0, std::size(RETURN_PATHS) - 1);
  playSfx(*scene, RETURN_PATHS[distribution(this->random)]);
}

void CrumbleBlock::emitDust() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  event::EventManager *events = scene->getService<event::EventManager>();
  if (events == nullptr)
    return;

  const Vec2 origin = this->body->getPosition();
  std::vector<Vec2> positions;
  positions.reserve(this->tiles.size());
  for (const Tile &tile : this->tiles) {
    if (!tile.visible)
      continue;
    positions.push_back(origin + tile.position + Vec2{4.0f, 6.0f});
  }

  events->emit(CrumbleBlockDustEvent(std::move(positions)));
}

void CrumbleBlock::startShaking(bool onTop) {
  this->state = State::Shaking;
  this->shakeTimer = onTop ? SHAKE_DURATION_TOP : SHAKE_DURATION_CLIMB;
  this->shakeSampleTimer = 0.0f;
  this->waitOnTop = onTop;
  this->waitTimer = WAIT_TOP_SECONDS;
  this->dustBurstsRemaining = onTop ? 1 : 3;
  this->dustTimer = DUST_INTERVAL;

  for (std::size_t i = 0; i < this->tiles.size(); i++) {
    Tile &tile = this->tiles[i];
    tile.position = {static_cast<float>(i) * TILE_SIZE, 0.0f};
    tile.scale = 1.0f;
    tile.color = Color::WHITE;
    tile.visible = true;
    tile.falling = false;
    tile.restoring = false;
  }

  this->playDisintegrate();
  this->emitDust();
}

void CrumbleBlock::updateShake(float dt) {
  this->shakeTimer -= dt;
  if (this->shakeTimer <= 0.0f) {
    this->stopShaking();
    return;
  }

  this->shakeSampleTimer += dt;
  while (this->shakeSampleTimer >= SHAKE_SAMPLE_SECONDS) {
    this->shakeSampleTimer -= SHAKE_SAMPLE_SECONDS;
    std::uniform_int_distribution<std::size_t> distribution(
        0, SHAKE_OFFSETS.size() - 1);

    for (std::size_t i = 0; i < this->tiles.size(); i++) {
      const Vec2 offset{
          static_cast<float>(SHAKE_OFFSETS[distribution(this->random)]),
          static_cast<float>(SHAKE_OFFSETS[distribution(this->random)])};
      this->tiles[i].position =
          Vec2{static_cast<float>(i) * TILE_SIZE, 0.0f} + offset;
    }
  }
}

void CrumbleBlock::stopShaking() {
  this->shakeTimer = 0.0f;
  for (std::size_t i = 0; i < this->tiles.size(); i++)
    this->tiles[i].position = {static_cast<float>(i) * TILE_SIZE, 0.0f};
}

void CrumbleBlock::startOutlineFade(float to) {
  this->outlineFrom = 1.0f - to;
  this->outlineTo = to;
  this->outlineTimer = 0.0f;
  this->outlineAlpha = this->outlineFrom;
  this->outlineAnimating = true;
}

void CrumbleBlock::updateOutline(float dt) {
  if (!this->outlineAnimating)
    return;

  this->outlineTimer += dt / OUTLINE_FADE_SECONDS;
  const float t = std::min(this->outlineTimer, 1.0f);
  this->outlineAlpha =
      this->outlineFrom +
      (this->outlineTo - this->outlineFrom) * cubeInOut(t);
  if (this->outlineTimer >= 1.0f) {
    this->outlineAlpha = this->outlineTo;
    this->outlineAnimating = false;
  }
}

void CrumbleBlock::startCrumble() {
  this->state = State::Crumbling;
  this->crumbleTimer = CRUMBLE_WAIT_SECONDS;
  this->stopShaking();
  this->body->setEnabled(false);
  this->startOutlineFade(1.0f);

  for (std::size_t k = 0; k < this->fallOrder.size(); k++) {
    Tile &tile = this->tiles[this->fallOrder[k]];
    tile.falling = true;
    tile.fallDelay = FALL_DELAY * static_cast<float>(k % 4);
    tile.fallTime = 0.0f;
    tile.fallFrom = {};
    tile.fallDistance = 0.0f;
    tile.restoring = false;
    tile.color = Color{0.5f, 0.5f, 0.5f, 1.0f};
    tile.scale = 1.0f;
    tile.visible = true;
  }
}

void CrumbleBlock::startRestore() {
  this->state = State::Idle;
  this->startOutlineFade(0.0f);
  this->body->setEnabled(true);

  for (std::size_t k = 0; k < this->fallOrder.size(); k++) {
    Tile &tile = this->tiles[this->fallOrder[k]];
    tile.falling = false;
    tile.visible = false;
    tile.restoring = true;
    tile.restoreDelay = FALL_DELAY * static_cast<float>(k % 4);
    tile.restoreTime = 0.0f;
    tile.restoreTarget = {static_cast<float>(k) * TILE_SIZE, 0.0f};
    tile.scale = 1.0f;
    tile.color = Color::WHITE;
  }
}

void CrumbleBlock::updateTiles(float dt) {
  for (Tile &tile : this->tiles) {
    if (tile.falling) {
      if (tile.fallDelay > 0.0f) {
        tile.fallDelay -= dt;
        continue;
      }

      if (tile.fallTime == 0.0f) {
        tile.fallFrom = tile.position;
        const float centerX = tile.position.getX() + 4.0f;
        tile.fallDistance =
            (std::fmod(centerX * 7.0f, 3.0f) + 1.0f) * 12.0f;
      }

      tile.fallTime += dt / FALL_DURATION;
      const float t = std::min(tile.fallTime, 1.0f);
      tile.position =
          tile.fallFrom + Vec2{0.0f, cubeIn(t) * tile.fallDistance};
      const float fade = 1.0f - t;
      tile.color = Color{0.5f, 0.5f, 0.5f, fade};
      tile.scale = 1.0f - 0.5f * t;
      if (tile.fallTime >= 1.0f) {
        tile.visible = false;
        tile.falling = false;
      }
      continue;
    }

    if (!tile.restoring)
      continue;

    if (tile.restoreDelay > 0.0f) {
      tile.restoreDelay -= dt;
      if (tile.restoreDelay > 0.0f)
        continue;
    }

    if (tile.restoreTime == 0.0f) {
      tile.visible = true;
      tile.color = Color::WHITE;
      tile.position = tile.restoreTarget;
      this->playReturn();
    }

    tile.restoreTime += dt / RESTORE_DURATION;
    if (tile.restoreTime >= 1.0f) {
      tile.scale = 1.0f;
      tile.restoring = false;
    } else {
      tile.scale = 1.0f + 0.2f * bounceOut(1.0f - tile.restoreTime);
    }
  }
}

void CrumbleBlock::update(float dt) {
  this->updateTiles(dt);
  this->updateOutline(dt);

  switch (this->state) {
  case State::Idle:
    if (this->player == nullptr || this->player->isDead())
      break;
    if (this->hasPlayerOnTop(*this->player))
      this->startShaking(true);
    else if (this->hasPlayerClimbing(*this->player))
      this->startShaking(false);
    break;
  case State::Shaking:
    this->updateShake(dt);
    if (this->dustBurstsRemaining > 0) {
      this->dustTimer -= dt;
      if (this->dustTimer <= 0.0f) {
        this->dustTimer += DUST_INTERVAL;
        this->emitDust();
        this->dustBurstsRemaining--;
        if (this->dustBurstsRemaining == 0)
          this->waitTimer = WAIT_TOP_SECONDS;
      }
      break;
    }
    if (this->waitOnTop &&
        (this->player == nullptr || this->player->isDead() ||
         !this->hasPlayerOnTop(*this->player))) {
      this->startCrumble();
      break;
    }
    this->waitTimer -= dt;
    if (this->waitTimer <= 0.0f)
      this->startCrumble();
    break;
  case State::Crumbling:
    this->crumbleTimer -= dt;
    if (this->crumbleTimer <= 0.0f)
      this->state = State::WaitingRestore;
    break;
  case State::WaitingRestore:
    if (!this->overlapsBlocker())
      this->startRestore();
    break;
  }
}

void CrumbleBlock::present(float) {}

void CrumbleBlock::draw(Canvas2D &canvas) {
  const Vec2 origin = this->body->getPosition();
  const int depth = static_cast<int>(GameDepth::MapForegroundTerrain);

  if (this->outlineAlpha > 0.0f) {
    for (std::size_t i = 0; i < this->outlineFrames.size(); i++) {
      const Subtexture &outline = this->outlineFrames[i];
      if (outline.isEmpty())
        continue;

      canvas.draw(outline,
                  origin.getX() + static_cast<float>(i) * TILE_SIZE,
                  origin.getY(), Color::WHITE.withAlpha(this->outlineAlpha),
                  depth);
    }
  }

  for (const Tile &tile : this->tiles) {
    if (!tile.visible || tile.frame.isEmpty())
      continue;

    const float x = origin.getX() + tile.position.getX();
    const float y = origin.getY() + tile.position.getY();
    if (tile.scale == 1.0f) {
      canvas.draw(tile.frame, x, y, tile.color, depth);
      continue;
    }

    canvas.push(x + 4.0f, y + 4.0f, tile.scale, tile.scale);
    canvas.draw(tile.frame, -4.0f, -4.0f, tile.color, depth);
    canvas.pop();
  }
}

} // namespace celeste::game

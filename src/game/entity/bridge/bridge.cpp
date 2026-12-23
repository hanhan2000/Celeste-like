#include "game/entity/bridge/bridge.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/bridge/bridge_tile.h"
#include "game/entity/player/player.h"
#include "game/event/bridge_collapse.h"
#include "game/event/bridge_collapse_end.h"
#include "game/event/bridge_support_break.h"
#include "game/map/room.h"
#include "game/render/depth.h"

#include <random>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::event;
using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *ATLAS_PATH = "atlases/Gameplay0/index.json";
constexpr int RENDER_OFFSET = 1500;

constexpr float TRIGGER_OFFSET = 112.0f;
constexpr float COLLAPSE_A_DISTANCE = 216.0f;
constexpr float COLLAPSE_B_DISTANCE = 104.0f;
constexpr float COLLAPSE_INTERVAL = 0.2f;
constexpr float TILE_REMOVE_MARGIN = 124.0f;

struct TileDef {
  float sourceX;
  float width;
};

constexpr TileDef TILE_DEFS[] = {
    {0.0f, 16.0f}, {16.0f, 8.0f},  {24.0f, 8.0f}, {32.0f, 8.0f},
    {40.0f, 8.0f}, {48.0f, 8.0f},  {56.0f, 8.0f}, {64.0f, 8.0f},
    {72.0f, 8.0f}, {80.0f, 16.0f}, {96.0f, 8.0f},
};
constexpr int TILE_COUNT = 11;

float randomRange(std::mt19937 &random, float min, float max) {
  std::uniform_real_distribution<float> distribution(min, max);
  return distribution(random);
}

} // namespace

Bridge::Bridge(const Vec2 &position, float width, float gapStartX,
               float gapEndX, float levelBottom, const TextureAtlas &atlas)
    : position(position), width(width) {
  const float fallLimitY = levelBottom + TILE_REMOVE_MARGIN;
  const float limitX = position.getX() + width;
  std::mt19937 patternRandom{1};
  std::uniform_int_distribution<int> variantDistribution(2, 7);

  float x = position.getX();
  int index = 0;
  while (x < limitX) {
    const TileDef &definition =
        (index >= 2 && index <= 7)
            ? TILE_DEFS[variantDistribution(patternRandom)]
            : TILE_DEFS[index];

    if (x < gapStartX || x >= gapEndX) {
      auto tile = std::make_unique<BridgeTile>(
          Vec2{x, position.getY()}, definition.width, definition.sourceX, atlas,
          this->oneWay, fallLimitY);
      this->liveTiles.push_back(tile.get());
      this->tiles.push_back(std::move(tile));
    }

    x += definition.width;
    index = (index + 1) % TILE_COUNT;
  }
}

void Bridge::spawn(Room &room, const EntityData &data) {
  if (data.nodes.size() < 2 || data.width <= 0.0f)
    return;

  TextureAtlas *atlas =
      room.getScene().getAssets().load<TextureAtlas>(ATLAS_PATH);
  if (atlas == nullptr)
    return;

  const float levelX = static_cast<float>(room.getAsset().getX());
  const Vec2 position{levelX + data.x,
                      static_cast<float>(room.getAsset().getY()) + data.y};
  Bridge &bridge =
      room.spawn<Bridge>(position, data.width, levelX + data.nodes[0].x,
                          levelX + data.nodes[1].x, room.getBottom(), *atlas);
  bridge.setOrder(room.getRenderOrder() + RENDER_OFFSET);
}

void Bridge::activate(PhysicsWorld2D &world) {
  Scene *scene = this->getScene();
  this->player = scene != nullptr ? scene->findFirst<Player>() : nullptr;

  for (auto &tile : this->tiles)
    tile->attach(world);
}

void Bridge::deactivate() {
  this->stopCollapseLoop();
  this->player = nullptr;

  for (auto &tile : this->tiles)
    tile->detach();
}

void Bridge::onRoomActivate(Room &room) {
  this->activate(room.getScene().getPhysicsSpace().getWorld2D());
}

void Bridge::onRoomDeactivate() { this->deactivate(); }

void Bridge::scheduleLeftTile(float delay) {
  if (this->liveTiles.empty())
    return;

  this->liveTiles.front()->fall(delay);
  this->liveTiles.erase(this->liveTiles.begin());
}

void Bridge::stopCollapseLoop() {
  if (!this->started || this->ended)
    return;

  this->ended = true;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  EventManager *events = scene->getService<EventManager>();
  if (events == nullptr)
    return;

  events->emit(BridgeCollapseEndEvent(*this));
}

bool Bridge::isDeckAt(const Vec2 &point) const {
  for (const auto &tile : this->tiles)
    if (tile->isDeckAt(point))
      return true;

  return false;
}

void Bridge::updateCollapse(float dt) {
  const float playerX = this->player->getCenter().getX();
  if (!this->started) {
    if (playerX >= this->position.getX() + TRIGGER_OFFSET) {
      this->started = true;
      this->collapseA = true;
      this->collapseB = true;

      Scene *scene = this->getScene();
      if (scene != nullptr) {
        EventManager *events = scene->getService<EventManager>();
        if (events != nullptr)
          events->emit(BridgeCollapseEvent(*this));
      }

      for (int i = 0; i < 11; i++)
        this->scheduleLeftTile(randomRange(this->random, 0.1f, 0.5f));
    }
  } else if (!this->liveTiles.empty()) {
    if (this->collapseA &&
        playerX > this->position.getX() + this->width - COLLAPSE_A_DISTANCE) {
      this->collapseA = false;
      for (int i = 0; i < 5 && this->liveTiles.size() > 8u; i++) {
        auto it = this->liveTiles.end() - 8;
        (*it)->fall(randomRange(this->random, 0.1f, 0.5f));
        this->liveTiles.erase(it);
      }
    } else if (this->collapseB && playerX > this->position.getX() +
                                                this->width -
                                                COLLAPSE_B_DISTANCE) {
      this->collapseB = false;
      for (int i = 0; i < 7 && !this->liveTiles.empty(); i++) {
        this->liveTiles.back()->fall(randomRange(this->random, 0.1f, 0.3f));
        this->liveTiles.pop_back();
      }
    } else if (this->collapseTimer <= 0.0f) {
      this->scheduleLeftTile(COLLAPSE_INTERVAL);
      this->collapseTimer = COLLAPSE_INTERVAL;
    } else {
      this->collapseTimer -= dt;
      if (this->liveTiles.size() >= 5u &&
          playerX >= this->liveTiles[4]->getPosition().getX())
        this->scheduleLeftTile(COLLAPSE_INTERVAL);
    }
  } else if (!this->ended) {
    this->stopCollapseLoop();
  }
}

void Bridge::update(float dt) {
  if (this->player == nullptr)
    return;

  if (!this->player->isDead())
    this->updateCollapse(dt);
  else if (this->started && this->liveTiles.empty() && !this->ended)
    this->stopCollapseLoop();

  for (auto &tile : this->tiles) {
    if (!tile->update(dt, this->random))
      continue;
    if (!tile->isSupport())
      continue;

    Scene *scene = this->getScene();
    if (scene == nullptr)
      continue;

    EventManager *events = scene->getService<EventManager>();
    if (events != nullptr)
      events->emit(BridgeSupportBreakEvent(*this, tile->getPosition()));
  }
}

void Bridge::draw(Canvas2D &canvas) {
  const int depth = static_cast<int>(GameDepth::Bridge);
  for (auto &tile : this->tiles)
    tile->draw(canvas, depth);
}

} // namespace celeste::game

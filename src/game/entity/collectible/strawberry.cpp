#include "game/entity/collectible/strawberry.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/player.h"
#include "game/event/strawberry_collected.h"
#include "game/map/room.h"
#include "game/render/depth.h"
#include "game/save/save.h"
#include "game/save/save_manager.h"
#include "game/save/save_progress.h"
#include "game/session/session_flags.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *STRAWBERRY_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *STRAWBERRY_TOUCH_SOUND =
    "audio/sfx/general/strawberry_touch.ogg";
constexpr const char *STRAWBERRY_COLLECT_SOUND =
    "audio/sfx/general/strawberry_collect.ogg";
constexpr const char *GOLDEN_BERRY_SOUND =
    "audio/sfx/general/strawberry_gold.ogg";

constexpr float IDLE_FRAME_DELAY = 0.1f;
constexpr float GOLD_IDLE_FRAME_DELAY = 0.08f;
constexpr float FLAP_FRAME_DELAY = 0.08f;
constexpr float COLLECT_FRAME_DELAY = 0.07f;
constexpr int COLLECT_FRAME_COUNT = 5;
constexpr int FLAP_STEP_COUNT = 27;
constexpr float WING_FLAP_SPEED = 20.0f;
constexpr float WING_FLAP_ACCEL = 170.0f;
constexpr float WING_FLAP_BOOST = -50.0f;
constexpr float WING_HOVER_RANGE = 5.0f;

} // namespace

Strawberry::Strawberry(Room &room, const Vec2 &position, int entityId,
                       bool winged, bool golden, bool carryGolden,
                       const TextureAtlas &atlas)
    : room(room), position(position), entityId(entityId), winged(winged),
      golden(golden), carryGolden(carryGolden) {
  this->getTransform().setPosition(position);
  this->startPosition = position;

  const std::string bodyPrefix = golden ? "collectables/goldberry/idle"
                                        : "collectables/strawberry/normal";
  for (int i = 0; i < 12; ++i) {
    const Subtexture *frame = atlas.get(
        bodyPrefix + (i < 10 ? "0" : "") + std::to_string(i));
    if (frame != nullptr)
      this->bodyFrames.push_back(*frame);
  }

  if (winged) {
    const std::string wingPrefix = golden ? "collectables/goldberry/wings"
                                          : "collectables/strawberry/wings";
    for (int i = 0; i < 10; ++i) {
      const Subtexture *frame = atlas.get(
          wingPrefix + (i < 10 ? "0" : "") + std::to_string(i));
      if (frame != nullptr)
        this->wingFrames.push_back(*frame);
    }
  }
}

void Strawberry::spawn(Room &room, const EntityData &data) {
  if (data.name != "strawberry" && data.name != "goldenBerry" &&
      data.name != "memorialTextController")
    return;

  TextureAtlas *atlas =
      room.getScene().getAssets().load<TextureAtlas>(STRAWBERRY_ATLAS);
  if (atlas == nullptr)
    return;

  SaveManager *saves = room.getScene().getService<SaveManager>();
  Save *save = saves != nullptr ? saves->getActive() : nullptr;
  const std::string levelName = room.getAsset().getName();
  if (save != nullptr) {
    const SaveProgress &progress = save->getProgress();
    if (data.name == "goldenBerry") {
      const bool completed =
          progress.getAreaProgress(progress.getCurrentAreaKey()).completed;
      if (progress.hasGoldenBerry() || !completed ||
          progress.getTotalCrystalHearts() < 16)
        return;
    } else if (progress.hasStrawberry(levelName, data.getInt("id", -1))) {
      return;
    } else if (data.name == "memorialTextController" &&
               (!progress.hasFlag(SESSION_FLAG_STARTED_FROM_BEGINNING) ||
                progress.hasFlag(SESSION_FLAG_DASH_USED))) {
      return;
    }
  } else if (data.name == "memorialTextController") {
    return;
  }

  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};
  const bool golden =
      data.name == "goldenBerry" || data.name == "memorialTextController";
  const bool winged = data.getBool("winged") ||
                      data.name == "memorialTextController";
  const bool carryGolden = data.name == "goldenBerry";

  Strawberry &strawberry = room.spawn<Strawberry>(
      room, position, data.getInt("id", -1), winged, golden, carryGolden,
      *atlas);
  strawberry.setOrder(room.getRenderOrder() + 8000);
}

bool Strawberry::overlaps(const Player &player) const {
  const AABB2D bounds = player.getBody()->getBounds();
  return bounds.min.getX() < this->position.getX() + 7.0f &&
         bounds.max.getX() > this->position.getX() - 7.0f &&
         bounds.min.getY() < this->position.getY() + 7.0f &&
         bounds.max.getY() > this->position.getY() - 7.0f;
}

int Strawberry::flapStep() const {
  return static_cast<int>(this->time / FLAP_FRAME_DELAY) % FLAP_STEP_COUNT;
}

const Subtexture *Strawberry::currentFrame() const {
  if (this->collected) {
    if (this->bodyFrames.size() < 12)
      return nullptr;
    int step = static_cast<int>(this->collectTime / COLLECT_FRAME_DELAY);
    if (step >= COLLECT_FRAME_COUNT)
      step = COLLECT_FRAME_COUNT - 1;
    return &this->bodyFrames[7 + step];
  }

  if (this->winged) {
    if (this->wingFrames.size() < 10)
      return nullptr;
    const int step = this->flapStep();
    if (step < 9)
      return &this->wingFrames[step];
    if (step < 18)
      return &this->wingFrames[step - 9];
    if (step < 26)
      return &this->wingFrames[step - 18];
    return &this->wingFrames[9];
  }

  if (this->bodyFrames.size() < 12)
    return nullptr;

  if (this->golden) {
    const int step =
        static_cast<int>(this->time / GOLD_IDLE_FRAME_DELAY) % 32;
    return &this->bodyFrames[step < 24 ? step % 6 : step - 24];
  }

  const int step = static_cast<int>(this->time / IDLE_FRAME_DELAY) % 36;
  return &this->bodyFrames[step < 28 ? step % 7 : step - 28];
}

void Strawberry::update(float dt) {
  this->time += dt;

  if (this->collected) {
    this->collectTime += dt;
    return;
  }

  if (this->winged) {
    const int step = this->flapStep();
    if (step != this->lastFlapStep &&
        (step == 4 || step == 13 || step == 22))
      this->flapSpeed = WING_FLAP_BOOST;
    this->lastFlapStep = step;

    this->position.setY(this->position.getY() + this->flapSpeed * dt);
    this->flapSpeed =
        std::min(this->flapSpeed + WING_FLAP_ACCEL * dt, WING_FLAP_SPEED);
    const float minY = this->startPosition.getY() - WING_HOVER_RANGE;
    const float maxY = this->startPosition.getY() + WING_HOVER_RANGE;
    if (this->position.getY() < minY)
      this->position.setY(minY);
    else if (this->position.getY() > maxY)
      this->position.setY(maxY);
  }

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Player *player = scene->findFirst<Player>();
  if (player == nullptr || player->isDead() || !this->overlaps(*player))
    return;

  this->collect(*player);
}

void Strawberry::collect(Player &player) {
  if (this->collected)
    return;
  this->collected = true;

  Scene *scene = this->getScene();
  if (this->carryGolden) {
    player.setGoldenBerry(true);
    if (scene != nullptr)
      playSfx(*scene, GOLDEN_BERRY_SOUND);
    return;
  }

  if (scene != nullptr) {
    if (this->golden) {
      playSfx(*scene, GOLDEN_BERRY_SOUND);
    } else {
      playSfx(*scene, STRAWBERRY_TOUCH_SOUND);
      playSfx(*scene, STRAWBERRY_COLLECT_SOUND);
    }
    event::EventManager *events = scene->getService<event::EventManager>();
    if (events != nullptr)
      events->emit(StrawberryCollectedEvent(this->room.getAsset().getName(),
                                            this->entityId, this->golden,
                                            this->winged));
  }
}

void Strawberry::draw(Canvas2D &canvas) {
  if (this->collected &&
      this->collectTime >= COLLECT_FRAME_DELAY * COLLECT_FRAME_COUNT)
    return;

  const Subtexture *frame = this->currentFrame();
  if (frame == nullptr)
    return;

  const float sourceWidth = frame->getSourceWidth();
  const float sourceHeight = frame->getSourceHeight();
  const float bob = !this->winged && !this->collected
                        ? std::sin(this->time * 4.0f) * 2.0f
                        : 0.0f;
  canvas.draw(*frame,
              this->position.getX() - sourceWidth * 0.5f,
              this->position.getY() + bob - sourceHeight * 0.5f,
              Color::WHITE, static_cast<int>(GameDepth::Player) + 1);
}

} // namespace celeste::game

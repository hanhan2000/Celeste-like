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

} // namespace

Strawberry::Strawberry(Room &room, const Vec2 &position, int entityId,
                       bool winged, bool golden, bool carryGolden,
                       const TextureAtlas &atlas)
    : room(room), position(position), entityId(entityId), winged(winged),
      golden(golden), carryGolden(carryGolden) {
  this->getTransform().setPosition(position);

  if (golden) {
    for (int i = 0; i < 12; ++i) {
      const Subtexture *frame =
          atlas.get(std::string("collectables/goldberry/idle") +
                    (i < 10 ? "0" : "") + std::to_string(i));
      if (frame != nullptr)
        this->frames.push_back(*frame);
    }
    if (this->frames.empty())
      if (const Subtexture *frame = atlas.get("collectables/goldberry/idle00"))
        this->frames.push_back(*frame);
    return;
  }

  const std::string prefix = "collectables/strawberry/normal";
  for (int i = 0; i < 8; ++i) {
    const Subtexture *frame =
        atlas.get(prefix + (i < 10 ? "0" : "") + std::to_string(i));
    if (frame != nullptr)
      this->frames.push_back(*frame);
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

void Strawberry::update(float dt) {
  if (this->collected)
    return;

  this->time += dt;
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
  if (this->collected || this->frames.empty())
    return;

  const Subtexture &frame =
      this->frames[static_cast<std::size_t>(this->time * 8.0f) %
                   this->frames.size()];
  const float sourceWidth = frame.getSourceWidth();
  const float sourceHeight = frame.getSourceHeight();
  const float bob = this->winged ? std::sin(this->time * 6.0f) * 3.0f
                                 : std::sin(this->time * 4.0f) * 2.0f;
  canvas.draw(frame,
              this->position.getX() - sourceWidth * 0.5f,
              this->position.getY() + bob - sourceHeight * 0.5f,
              Color::WHITE, static_cast<int>(GameDepth::Player) + 1);
}

} // namespace celeste::game

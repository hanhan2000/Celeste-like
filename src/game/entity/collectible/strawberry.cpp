#include "game/entity/collectible/strawberry.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/physics/body2d.h"
#include "engine/physics/physics_space.h"
#include "engine/physics/queries.h"
#include "engine/physics/shape2d.h"
#include "engine/physics/world2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/player/player.h"
#include "game/event/strawberry_collected.h"
#include "game/event/player_dash.h"
#include "game/event/strawberry_pulse.h"
#include "game/event/strawberry_wings_burst.h"
#include "game/map/room.h"
#include "game/physics_layers.h"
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
constexpr const char *STRAWBERRY_LAUGH_SOUND =
    "audio/sfx/general/strawberry_laugh.ogg";
constexpr const char *STRAWBERRY_FLYAWAY_SOUND =
    "audio/sfx/general/strawberry_flyaway.ogg";
constexpr const char *STRAWBERRY_PULSE_SOUND =
    "audio/sfx/general/strawberry_pulse.ogg";
constexpr const char *STRAWBERRY_WINGFLAP_SOUNDS[] = {
    "audio/sfx/general/strawberry_wingflap_01.ogg",
    "audio/sfx/general/strawberry_wingflap_02.ogg",
    "audio/sfx/general/strawberry_wingflap_03.ogg",
};
constexpr int STRAWBERRY_WINGFLAP_SOUND_COUNT =
    sizeof(STRAWBERRY_WINGFLAP_SOUNDS) /
    sizeof(STRAWBERRY_WINGFLAP_SOUNDS[0]);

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
constexpr float FLY_INITIAL_SPEED = -200.0f;
constexpr float FLY_TWEEN_TIME = 0.25f;
constexpr float FLY_RELAUNCH_TIME = 0.3f;
constexpr float FLY_RELAUNCH_DURATION = 0.5f;
constexpr float FLY_LAUGH_TIME = 0.1f;
constexpr float FLY_REMOVE_MARGIN = 16.0f;
constexpr float FOLLOW_DELAY = 0.3f;
constexpr float COLLECT_DELAY = 0.15f;
constexpr float WIGGLE_DURATION = 0.4f;
constexpr float WIGGLE_FREQUENCY = 4.0f;
constexpr float WIGGLE_SCALE = 0.35f;
constexpr float ROTATE_WIGGLE_DURATION = 0.5f;
constexpr float ROTATE_WIGGLE_FREQUENCY = 4.0f;
constexpr float ROTATE_WIGGLE_ANGLE = 30.0f * 0.017453292f;
constexpr float PULSE_ALPHA_NORMAL = 0.2f;
constexpr float PULSE_ALPHA_SOLID = 0.1f;
constexpr float STRAWBERRY_HITBOX_HALF_SIZE = 7.0f;
constexpr float LIGHT_START_RADIUS = 16.0f;
constexpr float LIGHT_END_RADIUS = 24.0f;
constexpr float LIGHT_PULSE_START = 6.0f;
constexpr float LIGHT_PULSE_END = 12.0f;
constexpr float LIGHT_PULSE_TIME = 0.5f;
constexpr float BLOOM_RADIUS = 12.0f;
constexpr float BLOOM_ALPHA = 1.0f;
constexpr float BLOOM_GOLDEN_ALPHA = 0.5f;
constexpr int IDLE_PULSE_STEP = 35;
constexpr int GOLD_IDLE_PULSE_STEP = 30;
constexpr int FLAP_PULSE_STEP = 25;

} // namespace

Strawberry::Strawberry(Room &room, const Vec2 &position, int entityId,
                       bool winged, bool golden, bool carryGolden,
                       const TextureAtlas &atlas)
    : room(room), position(position), entityId(entityId), winged(winged),
      golden(golden), carryGolden(carryGolden) {
  this->getTransform().setPosition(position);
  this->startPosition = position;
  this->wiggler.configure(WIGGLE_DURATION, WIGGLE_FREQUENCY);
  this->rotateWiggler.configure(ROTATE_WIGGLE_DURATION,
                                ROTATE_WIGGLE_FREQUENCY);
  const auto seed =
      static_cast<std::mt19937::result_type>(entityId) ^
      static_cast<std::mt19937::result_type>(
          static_cast<int>(position.getX() * 100.0f) * 73856093 ^
          static_cast<int>(position.getY() * 100.0f) * 19349663);
  this->random.seed(seed);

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
  strawberry.setOrder(FrontOfPlayerRenderOrder);
}

void Strawberry::onAttach() {
  if (!this->winged)
    return;

  Scene *scene = this->getScene();
  event::EventManager *events =
      scene != nullptr ? scene->getService<event::EventManager>() : nullptr;
  if (events == nullptr)
    return;

  this->subscriptions.push_back(events->subscribe<PlayerDashEvent>(
      [this](const PlayerDashEvent &event) { this->onDash(event); }));
}

void Strawberry::onDetach() {
  this->subscriptions.clear();

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Player *player = scene->findFirst<Player>();
  if (player != nullptr)
    player->getStrawberryTrail().remove(*this);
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

int Strawberry::animationStep() const {
  if (this->winged && !this->wingsLost)
    return this->flapStep();
  const float idleTime = this->time - this->idleStartTime;
  if (this->golden)
    return static_cast<int>(idleTime / GOLD_IDLE_FRAME_DELAY) % 32;
  return static_cast<int>(idleTime / IDLE_FRAME_DELAY) % 36;
}

const Subtexture *Strawberry::wingFrame(int step) const {
  if (this->wingFrames.size() < 10)
    return nullptr;
  if (step < 9)
    return &this->wingFrames[step];
  if (step < 18)
    return &this->wingFrames[step - 9];
  if (step < 26)
    return &this->wingFrames[step - 18];
  return &this->wingFrames[9];
}

void Strawberry::updatePulse() {
  if (this->winged && this->wingsLost && !this->wingsBurstDone)
    return;

  const int step = this->animationStep();
  const bool hasWings = this->winged && !this->wingsLost;
  const int pulseStep = hasWings       ? FLAP_PULSE_STEP
                        : this->golden ? GOLD_IDLE_PULSE_STEP
                                       : IDLE_PULSE_STEP;
  if (step != this->lastPulseStep && step == pulseStep)
    this->pulse();
  this->lastPulseStep = step;
}

bool Strawberry::overlapsSolid() const {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return false;

  const physics::BoxShape2D box{
      Vec2{STRAWBERRY_HITBOX_HALF_SIZE, STRAWBERRY_HITBOX_HALF_SIZE}};
  const core::Transform2D transform{this->position};
  physics::QueryFilter2D filter;
  filter.mask = LayerWorld | LayerObstacle;
  return !scene->getPhysicsSpace()
              .getWorld2D()
              .overlap(box, transform, filter)
              .empty();
}

void Strawberry::pulse() {
  this->pulseTimer = LIGHT_PULSE_TIME;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  playSfx(*scene, STRAWBERRY_PULSE_SOUND);

  event::EventManager *events = scene->getService<event::EventManager>();
  if (events == nullptr)
    return;

  const float alpha =
      this->overlapsSolid() ? PULSE_ALPHA_SOLID : PULSE_ALPHA_NORMAL;
  events->emit(StrawberryPulseEvent(this->position, alpha));
}

bool Strawberry::isCollectFinished() const {
  return this->collected &&
         this->collectTime >= COLLECT_FRAME_DELAY * COLLECT_FRAME_COUNT;
}

float Strawberry::bobOffset() const {
  if ((this->winged && !this->wingsLost) || this->collected)
    return 0.0f;
  return std::sin(this->wobbleTime) * 2.0f;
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

  if (this->winged && (!this->wingsLost || !this->wingsBurstDone))
    return this->wingFrame(this->wingsLost ? this->wingFreezeStep
                                           : this->animationStep());

  if (this->bodyFrames.size() < 12)
    return nullptr;

  const int step = this->animationStep();
  if (this->golden) {
    return &this->bodyFrames[step < 24 ? step % 6 : step - 24];
  }

  return &this->bodyFrames[step < 28 ? step % 7 : step - 28];
}

void Strawberry::update(float dt) {
  if (this->gone)
    return;

  this->time += dt;
  if (this->pulseTimer > 0.0f)
    this->pulseTimer = std::max(this->pulseTimer - dt, 0.0f);
  if (!this->collected && (!this->winged || this->wingsLost))
    this->wobbleTime += dt * 4.0f;

  this->wiggler.update(dt);
  this->rotateWiggler.update(dt);

  if (!this->wingsBurstDone) {
    this->wingFreezeTimer = std::max(this->wingFreezeTimer - dt, 0.0f);
    if (this->wingFreezeTimer <= 0.0f) {
      this->wingsBurstDone = true;
      this->idleStartTime = this->time;
      Scene *scene = this->getScene();
      event::EventManager *events =
          scene != nullptr ? scene->getService<event::EventManager>() : nullptr;
      if (events != nullptr)
        events->emit(StrawberryWingsBurstEvent(this->position));
    }
  }

  if (this->collected) {
    this->collectTime += dt;
    return;
  }

  this->updatePulse();

  if (this->following) {
    this->updateFollowing(dt);
    return;
  }

  if (this->flyingAway) {
    this->updateFlyingAway(dt);
    return;
  }

  const int step = this->animationStep();
  const bool hasWings = this->winged && !this->wingsLost;

  if (hasWings) {
    if (step != this->lastFlapStep &&
        (step == 4 || step == 13 || step == 22)) {
      this->flapSpeed = WING_FLAP_BOOST;
      Scene *scene = this->getScene();
      if (scene != nullptr) {
        std::uniform_int_distribution<int> distribution(
            0, STRAWBERRY_WINGFLAP_SOUND_COUNT - 1);
        playSfx(*scene,
                STRAWBERRY_WINGFLAP_SOUNDS[distribution(this->random)]);
      }
    }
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

  this->touch(*player);
}

void Strawberry::touch(Player &player) {
  if (this->collected || this->following || this->flyingAway)
    return;

  if (this->carryGolden) {
    this->collect(player);
    return;
  }

  Scene *scene = this->getScene();
  this->following = true;
  this->followDelayTimer = FOLLOW_DELAY;
  this->collectTimer = 0.0f;
  player.getStrawberryTrail().add(*this);

  if (this->winged) {
    this->wingFreezeStep = this->flapStep();
    this->wingFreezeTimer = FOLLOW_DELAY;
    this->wingsBurstDone = false;
    this->wingsLost = true;
    this->flapSpeed = 0.0f;
  }

  this->wiggler.start();

  if (scene != nullptr)
    playSfx(*scene, STRAWBERRY_TOUCH_SOUND);
}

void Strawberry::updateFollowing(float dt) {
  Scene *scene = this->getScene();
  Player *player = scene != nullptr ? scene->findFirst<Player>() : nullptr;
  if (player == nullptr || player->isDead()) {
    this->following = false;
    return;
  }

  StrawberryTrail &trail = player->getStrawberryTrail();
  const int followIndex = trail.indexOf(*this);
  if (followIndex < 0) {
    this->following = false;
    return;
  }

  if (this->followDelayTimer > 0.0f) {
    this->followDelayTimer = std::max(this->followDelayTimer - dt, 0.0f);
    if (followIndex > 0)
      this->collectTimer = -COLLECT_DELAY;
    if (this->followDelayTimer > 0.0f)
      return;
  }

  math::Vec2 target;
  if (trail.getTarget(followIndex, target))
    this->position +=
        (target - this->position) * (1.0f - std::pow(0.01f, dt));

  if (!trail.isFirst(*this)) {
    this->collectTimer = -COLLECT_DELAY;
    return;
  }

  if (!player->isOnSafeGround()) {
    this->collectTimer = std::min(this->collectTimer, 0.0f);
    return;
  }

  this->collectTimer += dt;
  if (this->collectTimer > COLLECT_DELAY)
    this->collect(*player);
}

void Strawberry::updateFlyingAway(float dt) {
  this->flyTimer += dt;

  Scene *scene = this->getScene();
  if (scene != nullptr) {
    if (!this->laughPlayed && this->flyTimer >= FLY_LAUGH_TIME) {
      this->laughPlayed = true;
      playSfx(*scene, STRAWBERRY_LAUGH_SOUND);
    }
    if (!this->flyawayPlayed && this->flyTimer >= FLY_RELAUNCH_TIME) {
      this->flyawayPlayed = true;
      if (!this->following)
        playSfx(*scene, STRAWBERRY_FLYAWAY_SOUND);
    }
  }

  if (this->flyTimer < FLY_TWEEN_TIME) {
    const float t = this->flyTimer / FLY_TWEEN_TIME;
    const float remaining = 1.0f - t;
    this->flapSpeed = FLY_INITIAL_SPEED * remaining * remaining * remaining;
  } else if (this->flyTimer < FLY_RELAUNCH_TIME) {
    this->flapSpeed = 0.0f;
  } else {
    const float t = std::min(
        (this->flyTimer - FLY_RELAUNCH_TIME) / FLY_RELAUNCH_DURATION, 1.0f);
    this->flapSpeed = FLY_INITIAL_SPEED * t;
  }

  this->position.setY(this->position.getY() + this->flapSpeed * dt);

  const float top = static_cast<float>(this->room.getAsset().getY());
  if (this->position.getY() >= top - FLY_REMOVE_MARGIN)
    return;

  this->flyingAway = false;
  this->gone = true;
}

void Strawberry::onDash(const PlayerDashEvent &) {
  if (!this->winged || this->wingsLost || this->flyingAway ||
      this->collected || this->following || this->gone)
    return;

  this->flyingAway = true;
  this->flyTimer = 0.0f;
  this->flapSpeed = FLY_INITIAL_SPEED;
  this->laughPlayed = false;
  this->flyawayPlayed = false;
  this->rotateWiggler.start();
}

void Strawberry::collect(Player &player) {
  if (this->collected)
    return;

  this->collected = true;
  this->following = false;
  player.getStrawberryTrail().remove(*this);

  Scene *scene = this->getScene();
  if (this->carryGolden) {
    player.setGoldenBerry(true);
    if (scene != nullptr)
      playSfx(*scene, GOLDEN_BERRY_SOUND);
    return;
  }

  if (scene != nullptr) {
    if (this->golden)
      playSfx(*scene, GOLDEN_BERRY_SOUND);
    else
      playSfx(*scene, STRAWBERRY_COLLECT_SOUND);

    event::EventManager *events = scene->getService<event::EventManager>();
    if (events != nullptr)
      events->emit(StrawberryCollectedEvent(this->room.getAsset().getName(),
                                            this->entityId, this->golden,
                                            this->winged));
  }
}

bool Strawberry::getLight(LightSource &light) const {
  if (this->gone || this->isCollectFinished())
    return false;

  const float pulse = this->pulseTimer / LIGHT_PULSE_TIME;
  light.position = {this->position.getX(),
                    this->position.getY() + this->bobOffset()};
  light.color = Color::WHITE;
  light.intensity = 1.0f;
  light.startRadius = LIGHT_START_RADIUS + LIGHT_PULSE_START * pulse;
  light.endRadius = LIGHT_END_RADIUS + LIGHT_PULSE_END * pulse;
  return true;
}

bool Strawberry::getBloom(BloomSource &bloom) const {
  if (this->gone || this->isCollectFinished())
    return false;

  bloom.position = {this->position.getX(),
                    this->position.getY() + this->bobOffset()};
  bloom.alpha = this->golden ? BLOOM_GOLDEN_ALPHA : BLOOM_ALPHA;
  bloom.radius = BLOOM_RADIUS;
  return true;
}

void Strawberry::draw(Canvas2D &canvas) {
  if (this->gone || this->isCollectFinished())
    return;

  const Subtexture *frame = this->currentFrame();
  if (frame == nullptr)
    return;

  const float sourceWidth = frame->getSourceWidth();
  const float sourceHeight = frame->getSourceHeight();
  const float scale = 1.0f + this->wiggler.getValue() * WIGGLE_SCALE;
  const float rotation =
      this->rotateWiggler.getValue() * ROTATE_WIGGLE_ANGLE;
  if (scale == 1.0f && rotation == 0.0f) {
    canvas.draw(*frame,
                this->position.getX() - sourceWidth * 0.5f,
                this->position.getY() + this->bobOffset() -
                    sourceHeight * 0.5f,
                Color::WHITE, static_cast<int>(GameDepth::Player) + 1);
    return;
  }

  canvas.push(this->position.getX(),
              this->position.getY() + this->bobOffset(), scale, scale);
  canvas.drawRotated(*frame, 0.0f, 0.0f, rotation, Color::WHITE,
                     static_cast<int>(GameDepth::Player) + 1);
  canvas.pop();
}

} // namespace celeste::game

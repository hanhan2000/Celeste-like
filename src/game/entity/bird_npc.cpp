#include "game/entity/bird_npc.h"

#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/audio/audio_types.h"
#include "engine/core/time.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/animation.h"
#include "game/asset/level_asset.h"
#include "game/cutscene/cs00_ending.h"
#include "game/entity/bridge/bridge.h"
#include "game/entity/player.h"
#include "game/map/level.h"
#include "game/render/depth.h"
#include "game/scene/scene.h"

#include <cmath>
#include <memory>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::audio;
using namespace celeste::math;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *FALL_ANIMATION_PATH = "animation/bird/fall.json";
constexpr const char *FLY_ANIMATION_PATH = "animation/bird/fly.json";
constexpr const char *IDLE_ANIMATION_PATH = "animation/bird/idle.json";
constexpr const char *PECK_ANIMATION_PATH = "animation/bird/peck.json";
constexpr const char *CROAK_ANIMATION_PATH = "animation/bird/croak.json";

constexpr const char *IN_SOUND_PATH = "audio/sfx/world/bird_in.ogg";
constexpr const char *LAND_SOUND_PATH =
    "audio/sfx/world/bird_land_dirt.ogg";
constexpr const char *PECK_SOUND_PATH = "audio/sfx/world/bird_peck.ogg";
constexpr const char *SQUAWK_SOUND_PATH =
    "audio/sfx/world/bird_squawk.ogg";
constexpr const char *STARTLE_SOUND_PATH =
    "audio/sfx/world/bird_startle.ogg";

constexpr int RENDER_OFFSET = 2500;
constexpr float BIRD_SFX_VOLUME = 0.5f;
constexpr float START_DELAY = 1.0f;
constexpr float TRIGGER_DISTANCE_X = 92.0f;
constexpr float TRIGGER_ABOVE_Y = 20.0f;
// 项目里桥面和鸟的落脚点都在 y=40，按脚底坐标取地面附近窗口
constexpr float TRIGGER_BELOW_Y = 4.0f;
constexpr float START_OFFSET_X = 32.0f;
constexpr float FLEE_START_SPEED_X = 20.0f;
constexpr float FLEE_START_SPEED_Y = -40.0f;
constexpr float FLEE_ACCELERATION_X = 140.0f;
constexpr float FLEE_ACCELERATION_Y = -120.0f;

// 对应原版 BirdNPC.OnFrameChange / Caw 的帧触发点
constexpr int PECK_SOUND_FRAME = 6;
constexpr int CROAK_SOUND_FRAME = 9;

} // namespace

BirdNPC::BirdNPC(Level &level, const Vec2 &position) : level(level) {
  this->getTransform().setPosition(position);
  this->startPosition = position;
  this->delay = START_DELAY;
}

void BirdNPC::spawn(Level &level, const EntityData &data) {
  if (data.getString("mode") != "DashingTutorial")
    return;

  const Vec2 position{
      static_cast<float>(level.getAsset().getX()) + data.x,
      static_cast<float>(level.getAsset().getY()) + data.y};

  BirdNPC &bird = level.spawn<BirdNPC>(level, position);
  bird.setOrder(level.getRenderOrder() + RENDER_OFFSET);
}

void BirdNPC::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  AssetScope &assets = scene->getAssets();
  this->fallAnimation = assets.load<Animation>(FALL_ANIMATION_PATH);
  this->flyAnimation = assets.load<Animation>(FLY_ANIMATION_PATH);
  this->idleAnimation = assets.load<Animation>(IDLE_ANIMATION_PATH);
  this->peckAnimation = assets.load<Animation>(PECK_ANIMATION_PATH);
  this->croakAnimation = assets.load<Animation>(CROAK_ANIMATION_PATH);

  this->inSound = assets.load<AudioClip>(IN_SOUND_PATH);
  this->landSound = assets.load<AudioClip>(LAND_SOUND_PATH);
  this->peckSound = assets.load<AudioClip>(PECK_SOUND_PATH);
  this->squawkSound = assets.load<AudioClip>(SQUAWK_SOUND_PATH);
  this->startleSound = assets.load<AudioClip>(STARTLE_SOUND_PATH);

  this->play(BirdAnimation::Idle);
  this->getTransform().setPosition(
      {this->startPosition.getX() + START_OFFSET_X,
       static_cast<float>(this->level.getAsset().getY())});
}

void BirdNPC::update(float dt) {
  if (this->fleeing) {
    this->updateFleeing(dt);
    return;
  }

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  if (this->triggered)
    return;

  if (this->delay > 0.0f) {
    this->delay -= dt;
    return;
  }

  Player *player = scene->findFirst<Player>();
  if (player == nullptr)
    return;

  this->updateDashingTutorial(*player);
}

void BirdNPC::updateFleeing(float dt) {
  const float direction = this->facingLeft ? -1.0f : 1.0f;
  this->fleeVelocity.setX(this->fleeVelocity.getX() +
                          direction * FLEE_ACCELERATION_X * dt);
  this->fleeVelocity.setY(this->fleeVelocity.getY() +
                          FLEE_ACCELERATION_Y * dt);
  this->setPosition(this->getPosition() + this->fleeVelocity * dt);

  const float levelTop = static_cast<float>(this->level.getAsset().getY());
  if (this->getY() > levelTop)
    return;

  this->fleeing = false;
  this->setVisible(false);
}

void BirdNPC::updateVisuals(float dt) {
  this->animationPlayer.update(dt);
  this->updateAnimationEvents();
  this->updateAnimationCompletion();
}

void BirdNPC::updateDashingTutorial(Player &player) {
  if (player.isDead() || player.isFrozen())
    return;

  const Vec2 foot = player.getFoot();
  if (foot.getX() <= this->startPosition.getX() - TRIGGER_DISTANCE_X)
    return;
  if (foot.getY() <= this->startPosition.getY() - TRIGGER_ABOVE_Y ||
      foot.getY() >= this->startPosition.getY() + TRIGGER_BELOW_Y)
    return;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  core::Time *time = scene->getService<core::Time>();
  if (time == nullptr)
    return;

  GameScene *gameScene = dynamic_cast<GameScene *>(scene);
  if (gameScene == nullptr)
    return;

  Bridge *bridge = scene->findFirst<Bridge>();
  if (!gameScene->playCutscene(std::make_unique<Cs00Ending>(
          player, *this, bridge, *time, *gameScene)))
    return;

  this->triggered = true;
}

void BirdNPC::play(BirdAnimation animation) {
  animation::Animation *target = nullptr;

  switch (animation) {
  case BirdAnimation::Fall:
    target = this->fallAnimation;
    break;
  case BirdAnimation::Fly:
    target = this->flyAnimation;
    break;
  case BirdAnimation::Idle:
    target = this->idleAnimation;
    break;
  case BirdAnimation::Peck:
    target = this->peckAnimation;
    break;
  case BirdAnimation::Croak:
    target = this->croakAnimation;
    break;
  }

  if (target == nullptr)
    return;

  this->currentAnimation = animation;
  this->lastFrameIndex = -1;
  this->squawkPlayed = false;
  this->animationPlayer.play(target);
}

void BirdNPC::updateAnimationEvents() {
  const int index = this->animationPlayer.getCurrentFrameIndex();
  if (index < 0 || index == this->lastFrameIndex)
    return;

  this->lastFrameIndex = index;

  if (this->currentAnimation == BirdAnimation::Peck &&
      index == PECK_SOUND_FRAME) {
    this->playSound(BirdSound::Peck);
    return;
  }

  if (this->currentAnimation != BirdAnimation::Croak || this->squawkPlayed ||
      index < CROAK_SOUND_FRAME)
    return;

  this->squawkPlayed = true;
  this->playSound(BirdSound::Squawk);
}

void BirdNPC::updateAnimationCompletion() {
  if (this->currentAnimation != BirdAnimation::Peck &&
      this->currentAnimation != BirdAnimation::Croak)
    return;
  if (!this->animationPlayer.isFinished())
    return;

  this->play(BirdAnimation::Idle);
}

void BirdNPC::playSound(BirdSound sound) {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  AudioManager *audio = scene->getService<AudioManager>();
  if (audio == nullptr)
    return;

  AudioClip *clip = nullptr;
  switch (sound) {
  case BirdSound::In:
    clip = this->inSound;
    break;
  case BirdSound::Land:
    clip = this->landSound;
    break;
  case BirdSound::Peck:
    clip = this->peckSound;
    break;
  case BirdSound::Squawk:
    clip = this->squawkSound;
    break;
  case BirdSound::Startle:
    clip = this->startleSound;
    break;
  }

  if (clip == nullptr)
    return;

  audio->play(*clip, AudioPlayOptions{.volume = BIRD_SFX_VOLUME});
}

void BirdNPC::startleAndFlyAway() {
  if (this->fleeing)
    return;

  this->facingLeft = !this->facingLeft;
  const float direction = this->facingLeft ? -1.0f : 1.0f;
  this->fleeVelocity = {direction * FLEE_START_SPEED_X, FLEE_START_SPEED_Y};
  this->playSound(BirdSound::Startle);
  this->play(BirdAnimation::Fly);
  this->fleeing = true;
}

void BirdNPC::setPosition(const Vec2 &position) {
  this->getTransform().setPosition(position);
}

void BirdNPC::draw(Canvas2D &canvas) {
  const animation::Frame *frame = this->animationPlayer.getCurrentFrame();
  if (frame == nullptr)
    return;

  const Subtexture subtexture = frame->getSubtexture();
  const float x = this->getX() - subtexture.getSourceWidth() * .5f;
  const float y = this->getY() - subtexture.getSourceHeight();
  const int depth = static_cast<int>(GameDepth::NPC);

  if (!this->facingLeft) {
    canvas.draw(subtexture, x, y, Color::WHITE, depth);
    return;
  }

  const float centerX = std::floor(x + subtexture.getSourceWidth() * .5f);
  canvas.push(centerX * 2.0f, 0.0f, -1.0f, 1.0f);
  canvas.draw(subtexture, x, y, Color::WHITE, depth);
  canvas.pop();
}

} // namespace celeste::game

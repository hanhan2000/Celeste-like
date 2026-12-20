#include "game/listener/sound_listener.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/audio/audio_types.h"
#include "engine/event/event_manager.h"
#include "game/event/player_dash.h"
#include "game/event/player_duck.h"
#include "game/event/player_footstep.h"
#include "game/event/player_jump.h"
#include "game/map/level.h"
#include "game/map/map.h"

#include <cstddef>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::audio;
using namespace celeste::event;
using namespace celeste::math;

namespace {

constexpr float PLAYER_SFX_VOLUME = 0.4f;

constexpr const char *JUMP_PATH = "audio/sfx/player/jump.ogg";
constexpr const char *JUMP_WALL_LEFT_PATH =
    "audio/sfx/player/jump_wall_left.ogg";
constexpr const char *JUMP_WALL_RIGHT_PATH =
    "audio/sfx/player/jump_wall_right.ogg";
constexpr const char *JUMP_CLIMB_LEFT_PATH =
    "audio/sfx/player/jump_climb_left.ogg";
constexpr const char *JUMP_CLIMB_RIGHT_PATH =
    "audio/sfx/player/jump_climb_right.ogg";
constexpr const char *DASH_RED_LEFT_PATH = "audio/sfx/player/dash_red_left.ogg";
constexpr const char *DASH_RED_RIGHT_PATH =
    "audio/sfx/player/dash_red_right.ogg";
constexpr const char *DASH_PINK_LEFT_PATH =
    "audio/sfx/player/dash_pink_left.ogg";
constexpr const char *DASH_PINK_RIGHT_PATH =
    "audio/sfx/player/dash_pink_right.ogg";
constexpr const char *FOOTSTEP_DIRT_PATHS[] = {
    "audio/sfx/player/footstep_dirt_01.ogg",
    "audio/sfx/player/footstep_dirt_02.ogg",
    "audio/sfx/player/footstep_dirt_03.ogg",
    "audio/sfx/player/footstep_dirt_04.ogg",
    "audio/sfx/player/footstep_dirt_05.ogg",
    "audio/sfx/player/footstep_dirt_06.ogg",
    "audio/sfx/player/footstep_dirt_07.ogg",
};
constexpr const char *FOOTSTEP_SNOW_PATHS[] = {
    "audio/sfx/player/footstep_snow_01.ogg",
    "audio/sfx/player/footstep_snow_02.ogg",
    "audio/sfx/player/footstep_snow_03.ogg",
    "audio/sfx/player/footstep_snow_04.ogg",
    "audio/sfx/player/footstep_snow_05.ogg",
    "audio/sfx/player/footstep_snow_06.ogg",
    "audio/sfx/player/footstep_snow_07.ogg",
};
constexpr const char *DUCK_PATHS[] = {
    "audio/sfx/player/duck_01.ogg",
    "audio/sfx/player/duck_02.ogg",
    "audio/sfx/player/duck_03.ogg",
};
constexpr const char *STAND_PATHS[] = {
    "audio/sfx/player/stand_01.ogg",
    "audio/sfx/player/stand_02.ogg",
    "audio/sfx/player/stand_03.ogg",
};

} // namespace

SoundListener::SoundListener(AudioManager &audio, AssetManager &assets,
                             const Map &map, std::mt19937 &random)
    : audio(audio), map(map), random(random) {
  this->jump = this->load(assets, JUMP_PATH);
  this->jumpWallLeft = this->load(assets, JUMP_WALL_LEFT_PATH);
  this->jumpWallRight = this->load(assets, JUMP_WALL_RIGHT_PATH);
  this->jumpClimbLeft = this->load(assets, JUMP_CLIMB_LEFT_PATH);
  this->jumpClimbRight = this->load(assets, JUMP_CLIMB_RIGHT_PATH);
  this->dashRedLeft = this->load(assets, DASH_RED_LEFT_PATH);
  this->dashRedRight = this->load(assets, DASH_RED_RIGHT_PATH);
  this->dashPinkLeft = this->load(assets, DASH_PINK_LEFT_PATH);
  this->dashPinkRight = this->load(assets, DASH_PINK_RIGHT_PATH);

  for (const char *path : FOOTSTEP_DIRT_PATHS) {
    AudioClip *clip = this->load(assets, path);
    if (clip != nullptr)
      this->footstepDirt.push_back(clip);
  }

  for (const char *path : FOOTSTEP_SNOW_PATHS) {
    AudioClip *clip = this->load(assets, path);
    if (clip != nullptr)
      this->footstepSnow.push_back(clip);
  }

  for (const char *path : DUCK_PATHS) {
    AudioClip *clip = this->load(assets, path);
    if (clip != nullptr)
      this->duckSounds.push_back(clip);
  }

  for (const char *path : STAND_PATHS) {
    AudioClip *clip = this->load(assets, path);
    if (clip != nullptr)
      this->standSounds.push_back(clip);
  }
}

AudioClip *SoundListener::load(AssetManager &assets, const char *path) {
  AudioClip *clip = assets.get<AudioClip>(path);
  if (clip != nullptr)
    this->audio.preload(*clip);

  return clip;
}

void SoundListener::subscribe(EventManager &events) {
  this->subscriptions.clear();
  this->subscriptions.push_back(events.subscribe<PlayerJumpEvent>(
      [this](const PlayerJumpEvent &event) { this->onPlayerJump(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerDashEvent>(
      [this](const PlayerDashEvent &event) { this->onPlayerDash(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerDuckEvent>(
      [this](const PlayerDuckEvent &event) { this->onPlayerDuck(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerFootstepEvent>(
      [this](const PlayerFootstepEvent &event) {
        this->onPlayerFootstep(event);
      }));
}

void SoundListener::onPlayerDash(const PlayerDashEvent &event) {
  const Vec2 &direction = event.getDirection();
  const bool right = direction.getY() < 0.0f ||
                     (direction.getY() == 0.0f && direction.getX() > 0.0f);

  AudioClip *clip = nullptr;
  if (event.isDashB())
    clip = right ? this->dashPinkRight : this->dashPinkLeft;
  else
    clip = right ? this->dashRedRight : this->dashRedLeft;

  if (clip == nullptr)
    return;

  this->audio.play(*clip, AudioPlayOptions{.volume = PLAYER_SFX_VOLUME});
}

void SoundListener::onPlayerDuck(const PlayerDuckEvent &event) {
  const std::vector<AudioClip *> *clips =
      event.getType() == PlayerDuckType::Duck ? &this->duckSounds
                                              : &this->standSounds;
  if (clips->empty())
    return;

  std::uniform_int_distribution<std::size_t> distribution(0, clips->size() - 1);
  AudioClip *clip = (*clips)[distribution(this->random)];
  this->audio.play(*clip, AudioPlayOptions{.volume = PLAYER_SFX_VOLUME});
}

void SoundListener::onPlayerFootstep(const PlayerFootstepEvent &event) {
  const Level &level = this->map.getCurrentLevel();
  const SurfaceType surface =
      level.getStepSurface(event.getFoot(), event.getHalfWidth());

  const std::vector<AudioClip *> *clips = nullptr;
  switch (surface) {
  case SurfaceType::Dirt:
    clips = &this->footstepDirt;
    break;
  case SurfaceType::Snow:
    clips = &this->footstepSnow;
    break;
  default:
    return;
  }

  if (clips->empty())
    return;

  std::uniform_int_distribution<std::size_t> distribution(0, clips->size() - 1);
  AudioClip *clip = (*clips)[distribution(this->random)];
  this->audio.play(*clip, AudioPlayOptions{.volume = PLAYER_SFX_VOLUME});
}

void SoundListener::onPlayerJump(const PlayerJumpEvent &event) {
  AudioClip *clip = nullptr;

  switch (event.getType()) {
  case PlayerJumpType::Normal:
    clip = this->jump;
    break;
  case PlayerJumpType::WallLeft:
    clip = this->jumpWallLeft;
    break;
  case PlayerJumpType::WallRight:
    clip = this->jumpWallRight;
    break;
  case PlayerJumpType::ClimbLeft:
    clip = this->jumpClimbLeft;
    break;
  case PlayerJumpType::ClimbRight:
    clip = this->jumpClimbRight;
    break;
  }

  if (clip == nullptr)
    return;

  this->audio.play(*clip, AudioPlayOptions{.volume = PLAYER_SFX_VOLUME});
}

} // namespace celeste::game

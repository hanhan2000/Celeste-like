#include "game/listener/sound_listener.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/event/event_manager.h"
#include "game/event/player_dash.h"
#include "game/event/player_jump.h"

namespace {

constexpr const char *JUMP_PATH = "audio/sfx/player/jump.ogg";
constexpr const char *JUMP_WALL_LEFT_PATH =
    "audio/sfx/player/jump_wall_left.ogg";
constexpr const char *JUMP_WALL_RIGHT_PATH =
    "audio/sfx/player/jump_wall_right.ogg";
constexpr const char *JUMP_CLIMB_LEFT_PATH =
    "audio/sfx/player/jump_climb_left.ogg";
constexpr const char *JUMP_CLIMB_RIGHT_PATH =
    "audio/sfx/player/jump_climb_right.ogg";
constexpr const char *DASH_RED_LEFT_PATH =
    "audio/sfx/player/dash_red_left.ogg";
constexpr const char *DASH_RED_RIGHT_PATH =
    "audio/sfx/player/dash_red_right.ogg";
constexpr const char *DASH_PINK_LEFT_PATH =
    "audio/sfx/player/dash_pink_left.ogg";
constexpr const char *DASH_PINK_RIGHT_PATH =
    "audio/sfx/player/dash_pink_right.ogg";

} // namespace

SoundListener::SoundListener(AudioManager &audio, AssetManager &assets)
    : audio(audio) {
  this->jump = this->load(assets, JUMP_PATH);
  this->jumpWallLeft = this->load(assets, JUMP_WALL_LEFT_PATH);
  this->jumpWallRight = this->load(assets, JUMP_WALL_RIGHT_PATH);
  this->jumpClimbLeft = this->load(assets, JUMP_CLIMB_LEFT_PATH);
  this->jumpClimbRight = this->load(assets, JUMP_CLIMB_RIGHT_PATH);
  this->dashRedLeft = this->load(assets, DASH_RED_LEFT_PATH);
  this->dashRedRight = this->load(assets, DASH_RED_RIGHT_PATH);
  this->dashPinkLeft = this->load(assets, DASH_PINK_LEFT_PATH);
  this->dashPinkRight = this->load(assets, DASH_PINK_RIGHT_PATH);
}

AudioClip *SoundListener::load(AssetManager &assets, const char *path) {
  AudioClip *clip = assets.get<AudioClip>(path);
  if (clip != nullptr)
    this->audio.preload(*clip);

  return clip;
}

void SoundListener::subscribe(EventManager &events) {
  events.subscribe<PlayerJumpEvent>(
      [this](const PlayerJumpEvent &event) { this->onPlayerJump(event); });
  events.subscribe<PlayerDashEvent>(
      [this](const PlayerDashEvent &event) { this->onPlayerDash(event); });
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

  this->audio.play(*clip);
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

  this->audio.play(*clip);
}

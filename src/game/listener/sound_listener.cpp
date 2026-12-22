#include "game/listener/sound_listener.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/audio/audio_types.h"
#include "engine/event/event_manager.h"
#include "game/event/bridge_collapse.h"
#include "game/event/bridge_collapse_end.h"
#include "game/event/bridge_support_break.h"
#include "game/event/granny_laugh.h"
#include "game/event/player_climb.h"
#include "game/event/player_dead.h"
#include "game/event/player_dash.h"
#include "game/event/player_duck.h"
#include "game/event/player_footstep.h"
#include "game/event/player_jump.h"
#include "game/event/player_wall_slide.h"
#include "game/event/snow_wall_fall.h"
#include "game/event/snow_wall_land.h"
#include "game/event/snow_wall_shake.h"
#include "game/map/room.h"
#include "game/map/level.h"
#include "game/map/surface.h"

#include <cstddef>
#include <cstdio>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::audio;
using namespace celeste::event;
using namespace celeste::math;

namespace {

constexpr float PLAYER_SFX_VOLUME = 0.4f;
constexpr float PLAYER_LOOP_FADE_OUT_SECONDS = 0.05f;
constexpr float DEATH_SFX_VOLUME = 0.5f;
constexpr float GRANNY_SFX_VOLUME = 0.5f;
constexpr float SNOW_WALL_SFX_VOLUME = 0.5f;
constexpr float SNOW_WALL_SHAKE_FADE_OUT_SECONDS = 0.05f;
constexpr float BRIDGE_SFX_VOLUME = 0.5f;
constexpr float BRIDGE_RUMBLE_FADE_OUT_SECONDS = 0.05f;

constexpr const char *JUMP_PATH = "audio/sfx/player/jump.ogg";
constexpr const char *JUMP_WALL_LEFT_PATH =
    "audio/sfx/player/jump_wall_left.ogg";
constexpr const char *JUMP_WALL_RIGHT_PATH =
    "audio/sfx/player/jump_wall_right.ogg";
constexpr const char *JUMP_CLIMB_LEFT_PATH =
    "audio/sfx/player/jump_climb_left.ogg";
constexpr const char *JUMP_CLIMB_RIGHT_PATH =
    "audio/sfx/player/jump_climb_right.ogg";
constexpr const char *DEATH_PATH = "audio/sfx/player/death.ogg";
constexpr const char *DASH_RED_LEFT_PATH = "audio/sfx/player/dash_red_left.ogg";
constexpr const char *DASH_RED_RIGHT_PATH =
    "audio/sfx/player/dash_red_right.ogg";
constexpr const char *DASH_PINK_LEFT_PATH =
    "audio/sfx/player/dash_pink_left.ogg";
constexpr const char *DASH_PINK_RIGHT_PATH =
    "audio/sfx/player/dash_pink_right.ogg";
constexpr const char *GRAB_DIRT_PATHS[] = {
    "audio/sfx/player/grab_dirt_01.ogg",
    "audio/sfx/player/grab_dirt_02.ogg",
    "audio/sfx/player/grab_dirt_03.ogg",
    "audio/sfx/player/grab_dirt_04.ogg",
    "audio/sfx/player/grab_dirt_05.ogg",
};
constexpr const char *GRAB_SNOW_PATHS[] = {
    "audio/sfx/player/grab_snow_01.ogg",
    "audio/sfx/player/grab_snow_02.ogg",
    "audio/sfx/player/grab_snow_03.ogg",
    "audio/sfx/player/grab_snow_04.ogg",
    "audio/sfx/player/grab_snow_05.ogg",
};
constexpr const char *HANDHOLD_DIRT_PATHS[] = {
    "audio/sfx/player/handhold_dirt_01.ogg",
    "audio/sfx/player/handhold_dirt_02.ogg",
    "audio/sfx/player/handhold_dirt_03.ogg",
    "audio/sfx/player/handhold_dirt_04.ogg",
    "audio/sfx/player/handhold_dirt_05.ogg",
};
constexpr const char *HANDHOLD_SNOW_PATHS[] = {
    "audio/sfx/player/handhold_snow_01.ogg",
    "audio/sfx/player/handhold_snow_02.ogg",
    "audio/sfx/player/handhold_snow_03.ogg",
    "audio/sfx/player/handhold_snow_04.ogg",
    "audio/sfx/player/handhold_snow_05.ogg",
};
constexpr const char *LETGO_PATHS[] = {
    "audio/sfx/player/letgo_01.ogg",
    "audio/sfx/player/letgo_02.ogg",
    "audio/sfx/player/letgo_03.ogg",
    "audio/sfx/player/letgo_04.ogg",
};
constexpr const char *CLIMB_LEDGE_PATHS[] = {
    "audio/sfx/player/climb_ledge_01.ogg",
    "audio/sfx/player/climb_ledge_02.ogg",
    "audio/sfx/player/climb_ledge_03.ogg",
    "audio/sfx/player/climb_ledge_04.ogg",
    "audio/sfx/player/climb_ledge_05.ogg",
};
constexpr const char *WALLSLIDE_PATH =
    "audio/sfx/player/wallslide_general.ogg";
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
constexpr const char *FOOTSTEP_BRIDGE_PATHS[] = {
    "audio/sfx/player/footstep_bridge_01.ogg",
    "audio/sfx/player/footstep_bridge_02.ogg",
    "audio/sfx/player/footstep_bridge_03.ogg",
    "audio/sfx/player/footstep_bridge_04.ogg",
    "audio/sfx/player/footstep_bridge_05.ogg",
    "audio/sfx/player/footstep_bridge_06.ogg",
    "audio/sfx/player/footstep_bridge_07.ogg",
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
constexpr const char *GRANNY_LAUGH_FIRST_PHRASE_PATH =
    "audio/sfx/granny/laugh_firstphrase.ogg";
constexpr int GRANNY_LAUGH_ONEHA_COUNT = 24;
constexpr const char *SNOW_WALL_SHAKE_PATH =
    "audio/sfx/world/snow_wall_shake.ogg";
constexpr const char *SNOW_WALL_RELEASE_PATH =
    "audio/sfx/world/snow_wall_release.ogg";
constexpr const char *SNOW_WALL_LAND_PATH =
    "audio/sfx/world/snow_wall_land.ogg";
constexpr const char *BRIDGE_RUMBLE_PATH =
    "audio/sfx/world/bridge_rumble_loop.ogg";
constexpr int BRIDGE_SUPPORT_BREAK_COUNT = 6;

} // namespace

template <std::size_t N>
void SoundListener::loadClips(AssetManager &assets,
                              const char *const (&paths)[N],
                              std::vector<AudioClip *> &clips) {
  for (const char *path : paths) {
    AudioClip *clip = this->load(assets, path);
    if (clip != nullptr)
      clips.push_back(clip);
  }
}

SoundListener::SoundListener(AudioManager &audio, AssetManager &assets,
                             const Level &level, std::mt19937 &random)
    : audio(audio), level(level), random(random) {
  this->jump = this->load(assets, JUMP_PATH);
  this->jumpWallLeft = this->load(assets, JUMP_WALL_LEFT_PATH);
  this->jumpWallRight = this->load(assets, JUMP_WALL_RIGHT_PATH);
  this->jumpClimbLeft = this->load(assets, JUMP_CLIMB_LEFT_PATH);
  this->jumpClimbRight = this->load(assets, JUMP_CLIMB_RIGHT_PATH);
  this->death = this->load(assets, DEATH_PATH);
  this->dashRedLeft = this->load(assets, DASH_RED_LEFT_PATH);
  this->dashRedRight = this->load(assets, DASH_RED_RIGHT_PATH);
  this->dashPinkLeft = this->load(assets, DASH_PINK_LEFT_PATH);
  this->dashPinkRight = this->load(assets, DASH_PINK_RIGHT_PATH);
  this->wallSlide = this->load(assets, WALLSLIDE_PATH);
  this->snowWallShake = this->load(assets, SNOW_WALL_SHAKE_PATH);
  this->snowWallRelease = this->load(assets, SNOW_WALL_RELEASE_PATH);
  this->snowWallLand = this->load(assets, SNOW_WALL_LAND_PATH);
  this->bridgeRumble = this->load(assets, BRIDGE_RUMBLE_PATH);

  this->loadClips(assets, FOOTSTEP_DIRT_PATHS, this->footstepSounds.dirt);
  this->loadClips(assets, FOOTSTEP_SNOW_PATHS, this->footstepSounds.snow);
  this->loadClips(assets, FOOTSTEP_BRIDGE_PATHS, this->footstepSounds.bridge);
  this->loadClips(assets, GRAB_DIRT_PATHS, this->grabSounds.dirt);
  this->loadClips(assets, GRAB_SNOW_PATHS, this->grabSounds.snow);
  this->loadClips(assets, HANDHOLD_DIRT_PATHS, this->handholdSounds.dirt);
  this->loadClips(assets, HANDHOLD_SNOW_PATHS, this->handholdSounds.snow);
  this->loadClips(assets, LETGO_PATHS, this->letGoSounds);
  this->loadClips(assets, CLIMB_LEDGE_PATHS, this->climbLedgeSounds);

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

  this->grannyLaughFirstPhrase =
      this->load(assets, GRANNY_LAUGH_FIRST_PHRASE_PATH);

  for (int i = 1; i <= GRANNY_LAUGH_ONEHA_COUNT; i++) {
    char path[64];
    std::snprintf(path, sizeof(path),
                  "audio/sfx/granny/laugh_oneha_%02d.ogg", i);

    AudioClip *clip = this->load(assets, path);
    if (clip != nullptr)
      this->grannyLaughOneHa.push_back(clip);
  }

  for (int i = 1; i <= BRIDGE_SUPPORT_BREAK_COUNT; i++) {
    char path[64];
    std::snprintf(path, sizeof(path),
                  "audio/sfx/world/bridge_support_break_%02d.ogg", i);

    AudioClip *clip = this->load(assets, path);
    if (clip != nullptr)
      this->bridgeSupportBreaks.push_back(clip);
  }
}

SoundListener::~SoundListener() {
  if (this->wallSlideHandle != INVALID_AUDIO_HANDLE)
    this->audio.stop(this->wallSlideHandle);
  for (const auto &entry : this->snowWallShakes)
    this->audio.stop(entry.second);
  for (const auto &entry : this->bridgeRumbles)
    this->audio.stop(entry.second);
}

AudioClip *SoundListener::load(AssetManager &assets, const char *path) {
  AudioClip *clip = assets.get<AudioClip>(path);
  if (clip != nullptr)
    this->audio.preload(*clip);

  return clip;
}

void SoundListener::subscribe(EventManager &events) {
  this->subscriptions.clear();
  this->subscriptions.push_back(events.subscribe<PlayerClimbEvent>(
      [this](const PlayerClimbEvent &event) { this->onPlayerClimb(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &event) { this->onPlayerDead(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerJumpEvent>(
      [this](const PlayerJumpEvent &event) { this->onPlayerJump(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerWallSlideSoundEvent>(
      [this](const PlayerWallSlideSoundEvent &event) {
        this->onPlayerWallSlideSound(event);
      }));
  this->subscriptions.push_back(events.subscribe<PlayerDashEvent>(
      [this](const PlayerDashEvent &event) { this->onPlayerDash(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerDuckEvent>(
      [this](const PlayerDuckEvent &event) { this->onPlayerDuck(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerFootstepEvent>(
      [this](const PlayerFootstepEvent &event) {
        this->onPlayerFootstep(event);
      }));
  this->subscriptions.push_back(events.subscribe<SnowWallShakeEvent>(
      [this](const SnowWallShakeEvent &event) {
        this->onSnowWallShake(event);
      }));
  this->subscriptions.push_back(events.subscribe<SnowWallFallEvent>(
      [this](const SnowWallFallEvent &event) {
        this->onSnowWallFall(event);
      }));
  this->subscriptions.push_back(events.subscribe<SnowWallLandEvent>(
      [this](const SnowWallLandEvent &event) {
        this->onSnowWallLand(event);
      }));
  this->subscriptions.push_back(events.subscribe<GrannyLaughEvent>(
      [this](const GrannyLaughEvent &event) { this->onGrannyLaugh(event); }));
  this->subscriptions.push_back(events.subscribe<BridgeCollapseEvent>(
      [this](const BridgeCollapseEvent &event) {
        this->onBridgeCollapse(event);
      }));
  this->subscriptions.push_back(events.subscribe<BridgeCollapseEndEvent>(
      [this](const BridgeCollapseEndEvent &event) {
        this->onBridgeCollapseEnd(event);
      }));
  this->subscriptions.push_back(events.subscribe<BridgeSupportBreakEvent>(
      [this](const BridgeSupportBreakEvent &event) {
        this->onBridgeSupportBreak(event);
      }));
}

void SoundListener::onPlayerDead(const PlayerDeadEvent &) {
  this->stopBridgeRumbles();
  this->stopWallSlideSound();

  if (this->death == nullptr)
    return;

  this->audio.play(*this->death,
                   AudioPlayOptions{.volume = DEATH_SFX_VOLUME});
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

void SoundListener::onPlayerClimb(const PlayerClimbEvent &event) {
  switch (event.getType()) {
  case PlayerClimbType::LetGo:
    this->playRandom(this->letGoSounds, PLAYER_SFX_VOLUME);
    return;
  case PlayerClimbType::ClimbLedge:
    this->playRandom(this->climbLedgeSounds, PLAYER_SFX_VOLUME);
    return;
  case PlayerClimbType::Grab:
  case PlayerClimbType::Handhold:
    break;
  }

  const SurfaceType surface =
      this->level.getCurrentRoom().getSurfaceAt(event.getWallPoint());
  const SurfaceSoundBank &bank =
      event.getType() == PlayerClimbType::Grab ? this->grabSounds
                                               : this->handholdSounds;
  const std::vector<AudioClip *> *clips = this->getSurfaceClips(bank, surface);
  if (clips == nullptr)
    return;

  this->playRandom(*clips, PLAYER_SFX_VOLUME);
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
  const Room &room = this->level.getCurrentRoom();
  const SurfaceType surface =
      room.getStepSurface(event.getFoot(), event.getHalfWidth());
  const std::vector<AudioClip *> *clips =
      this->getSurfaceClips(this->footstepSounds, surface);
  if (clips == nullptr)
    return;

  this->playRandom(*clips, PLAYER_SFX_VOLUME);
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

void SoundListener::onPlayerWallSlideSound(
    const PlayerWallSlideSoundEvent &event) {
  if (!event.isActive()) {
    this->stopWallSlideSound();
    return;
  }

  if (this->wallSlide == nullptr ||
      this->wallSlideHandle != INVALID_AUDIO_HANDLE)
    return;

  this->wallSlideHandle =
      this->audio.play(*this->wallSlide,
                       AudioPlayOptions{.volume = PLAYER_SFX_VOLUME,
                                        .loop = true});
}

void SoundListener::stopWallSlideSound() {
  if (this->wallSlideHandle == INVALID_AUDIO_HANDLE)
    return;

  this->audio.fadeOut(this->wallSlideHandle, PLAYER_LOOP_FADE_OUT_SECONDS);
  this->wallSlideHandle = INVALID_AUDIO_HANDLE;
}

const std::vector<AudioClip *> *
SoundListener::getSurfaceClips(const SurfaceSoundBank &bank,
                               SurfaceType surface) const {
  switch (surface) {
  case SurfaceType::Dirt:
    return &bank.dirt;
  case SurfaceType::Snow:
    return &bank.snow;
  case SurfaceType::Bridge:
    return &bank.bridge;
  default:
    return nullptr;
  }
}

void SoundListener::playRandom(const std::vector<AudioClip *> &clips,
                               float volume) {
  if (clips.empty())
    return;

  std::uniform_int_distribution<std::size_t> distribution(0, clips.size() - 1);
  AudioClip *clip = clips[distribution(this->random)];
  this->audio.play(*clip, AudioPlayOptions{.volume = volume});
}

void SoundListener::onSnowWallShake(const SnowWallShakeEvent &event) {
  if (this->snowWallShake == nullptr)
    return;

  const AudioHandle handle =
      this->audio.play(*this->snowWallShake,
                       AudioPlayOptions{.volume = SNOW_WALL_SFX_VOLUME});
  if (handle != INVALID_AUDIO_HANDLE)
    this->snowWallShakes[event.getSource()] = handle;
}

void SoundListener::onSnowWallFall(const SnowWallFallEvent &event) {
  this->stopSnowWallShake(event.getSource());

  if (this->snowWallRelease == nullptr)
    return;

  this->audio.play(*this->snowWallRelease,
                   AudioPlayOptions{.volume = SNOW_WALL_SFX_VOLUME});
}

void SoundListener::onSnowWallLand(const SnowWallLandEvent &) {
  if (this->snowWallLand == nullptr)
    return;

  this->audio.play(*this->snowWallLand,
                   AudioPlayOptions{.volume = SNOW_WALL_SFX_VOLUME});
}

void SoundListener::onGrannyLaugh(const GrannyLaughEvent &event) {
  if (event.getType() == GrannyLaughType::FirstPhrase) {
    if (this->grannyLaughFirstPhrase == nullptr)
      return;

    this->audio.play(*this->grannyLaughFirstPhrase,
                     AudioPlayOptions{.volume = GRANNY_SFX_VOLUME});
    return;
  }

  if (this->grannyLaughOneHa.empty())
    return;

  std::uniform_int_distribution<std::size_t> distribution(
      0, this->grannyLaughOneHa.size() - 1);
  AudioClip *clip = this->grannyLaughOneHa[distribution(this->random)];

  this->audio.play(*clip, AudioPlayOptions{.volume = GRANNY_SFX_VOLUME});
}

void SoundListener::stopSnowWallShake(const SnowWall *source) {
  const auto it = this->snowWallShakes.find(source);
  if (it == this->snowWallShakes.end())
    return;

  this->audio.fadeOut(it->second, SNOW_WALL_SHAKE_FADE_OUT_SECONDS);
  this->snowWallShakes.erase(it);
}

void SoundListener::onBridgeCollapse(const BridgeCollapseEvent &event) {
  if (this->bridgeRumble == nullptr)
    return;

  const Bridge *source = event.getSource();
  const auto existing = this->bridgeRumbles.find(source);
  if (existing != this->bridgeRumbles.end()) {
    this->audio.fadeOut(existing->second, BRIDGE_RUMBLE_FADE_OUT_SECONDS);
    this->bridgeRumbles.erase(existing);
  }

  const AudioHandle handle =
      this->audio.play(*this->bridgeRumble,
                       AudioPlayOptions{.volume = BRIDGE_SFX_VOLUME,
                                        .loop = true});
  if (handle != INVALID_AUDIO_HANDLE)
    this->bridgeRumbles[source] = handle;
}

void SoundListener::onBridgeCollapseEnd(
    const BridgeCollapseEndEvent &event) {
  const auto it = this->bridgeRumbles.find(event.getSource());
  if (it == this->bridgeRumbles.end())
    return;

  this->audio.fadeOut(it->second, BRIDGE_RUMBLE_FADE_OUT_SECONDS);
  this->bridgeRumbles.erase(it);
}

void SoundListener::onBridgeSupportBreak(
    const BridgeSupportBreakEvent &) {
  if (this->bridgeSupportBreaks.empty())
    return;

  std::uniform_int_distribution<std::size_t> distribution(
      0, this->bridgeSupportBreaks.size() - 1);
  AudioClip *clip = this->bridgeSupportBreaks[distribution(this->random)];
  this->audio.play(*clip, AudioPlayOptions{.volume = BRIDGE_SFX_VOLUME});
}

void SoundListener::stopBridgeRumbles() {
  for (const auto &entry : this->bridgeRumbles)
    this->audio.fadeOut(entry.second, BRIDGE_RUMBLE_FADE_OUT_SECONDS);
  this->bridgeRumbles.clear();
}

} // namespace celeste::game

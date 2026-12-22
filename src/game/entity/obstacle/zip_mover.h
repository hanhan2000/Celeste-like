#pragma once

#include "engine/audio/audio_types.h"
#include "engine/render/texture.h"
#include "game/entity/obstacle/solid_block.h"

#include <array>
#include <random>
#include <vector>

namespace celeste::game {

class TextureAtlas;
class Room;
struct EntityData;

class ZipMover : public SolidBlock {
private:
  enum class State {
    Idle,
    TriggerShaking,
    MovingToTarget,
    WaitingAtTarget,
    MovingToStart,
    WaitingAtStart,
  };

  State state = State::Idle;
  Player *player = nullptr;

  math::Vec2 startPosition;
  math::Vec2 targetPosition;

  float progress = 0.0f;
  float percent = 0.0f;
  float waitTimer = 0.0f;
  float shakeTimer = 0.0f;
  math::Vec2 shakeOffset;
  int lightFrame = 1;

  audio::AudioHandle touchSound = audio::INVALID_AUDIO_HANDLE;
  audio::AudioHandle impactSound = audio::INVALID_AUDIO_HANDLE;
  audio::AudioHandle returnSound = audio::INVALID_AUDIO_HANDLE;

  std::array<render::Subtexture, 9> edges;
  std::vector<render::Subtexture> cogs;
  render::Subtexture pathCog;
  std::array<render::Subtexture, 4> lights;

  std::mt19937 random{0};

  static float sineIn(float t);
  static float mod(float value, float modulus);
  bool hasReached(const math::Vec2 &destination) const;
  bool hasPlayerClimbingSide(const Player &player) const;
  void startShaking(float duration);
  void updateShake(float dt);
  audio::AudioHandle playSound(const char *path) const;
  void stopSound(audio::AudioHandle &handle);
  void stopSounds();
  void drawPathCogs(render::Canvas2D &canvas, const math::Vec2 &offset,
                    bool shadow, int depth) const;
  void drawInnerCogs(render::Canvas2D &canvas,
                     const math::Vec2 &position) const;

public:
  ZipMover(const math::Vec2 &position, const math::Vec2 &target, float width,
           float height);

  static void spawn(Room &room, const EntityData &data);

  math::Vec2 getShakeOffset() const override { return this->shakeOffset; }

  void onAttach() override;
  void onDetach() override;

  void checkTrigger(Player &player) override;

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

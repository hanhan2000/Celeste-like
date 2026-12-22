#pragma once

#include "engine/render/color.h"
#include "engine/render/texture.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/entity/obstacle/platform.h"

#include <random>
#include <vector>

namespace celeste::game {

class Player;
class Room;
class TextureAtlas;
struct EntityData;

// 对应原版 CrumblePlatform：细长碎裂石板，踩上或攀爬侧面后抖动、碎裂并延迟复原。
class CrumbleBlock : public Obstacle, public Platform {
private:
  enum class State { Idle, Shaking, Crumbling, WaitingRestore };

  struct Tile {
    render::Subtexture frame;
    math::Vec2 position;
    float scale = 1.0f;
    render::Color color = render::Color::WHITE;
    bool visible = true;

    bool falling = false;
    float fallDelay = 0.0f;
    float fallTime = 0.0f;
    math::Vec2 fallFrom;
    float fallDistance = 0.0f;

    bool restoring = false;
    float restoreDelay = 0.0f;
    float restoreTime = 0.0f;
    math::Vec2 restoreTarget;
  };

  State state = State::Idle;
  Room *room = nullptr;
  Player *player = nullptr;

  std::vector<Tile> tiles;
  std::vector<int> fallOrder;
  std::vector<render::Subtexture> outlineFrames;
  float outlineAlpha = 0.0f;
  float outlineFrom = 0.0f;
  float outlineTo = 0.0f;
  float outlineTimer = 0.0f;
  bool outlineAnimating = false;

  float shakeTimer = 0.0f;
  float shakeSampleTimer = 0.0f;
  bool waitOnTop = false;
  float waitTimer = 0.0f;
  int dustBurstsRemaining = 0;
  float dustTimer = 0.0f;
  float crumbleTimer = 0.0f;
  std::mt19937 random{0};

  bool hasPlayerOnTop(const Player &player) const;
  bool hasPlayerClimbing(const Player &player) const;
  bool overlapsBlocker() const;
  void startShaking(bool onTop);
  void updateShake(float dt);
  void stopShaking();
  void startCrumble();
  void startRestore();
  void startOutlineFade(float to);
  void updateOutline(float dt);
  void updateTiles(float dt);
  void emitDust();
  void playDisintegrate();
  void playReturn();

public:
  CrumbleBlock(Room &room, const math::Vec2 &position, float width,
               const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  const physics::Body2D *getSolidBody() const override;

  void checkTrigger(Player &player) override;

  void trigger() override {}

  void update(float dt) override;

  void present(float alpha) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

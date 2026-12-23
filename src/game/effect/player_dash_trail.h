#pragma once

#include "engine/render/canvas_item.h"
#include "engine/render/color.h"
#include "game/entity/player/player_snapshot.h"

#include <vector>

namespace celeste::render {
class Canvas2D;
class CanvasSpace;
} // namespace celeste::render

namespace celeste::game {

class Player;

class PlayerDashTrail final : public render::CanvasItem {
private:
  static constexpr float DURATION = 1.0f;
  static constexpr float INITIAL_ALPHA = 0.75f;
  static constexpr int MAX_SNAPSHOTS = 64;
  static constexpr float SECOND_DELAY = .08f;

  struct Snapshot {
    PlayerSnapshot visual;
    render::Color color;
    float elapsed = 0.0f;
  };

  Player &player;
  std::vector<Snapshot> snapshots;

  bool pendingFirst = false;
  bool pendingSecond = false;
  bool dashB = false;
  float secondDelay = 0.0f;

  void capture();
  void add(const PlayerSnapshot &visual, const render::Color &color);
  void clear();

  static void drawVisual(render::Canvas2D &canvas,
                         const PlayerSnapshot &visual,
                         const render::Color &color);

public:
  PlayerDashTrail(Player &player, render::CanvasSpace &space, int order);

  void onDash(bool dashB);
  void onDead();
  void update(float dt);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

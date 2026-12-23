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

class PlayerDashTrail final : public render::CanvasItem {
private:
  static constexpr float DURATION = 1.0f;
  static constexpr float INITIAL_ALPHA = 0.75f;
  static constexpr int MAX_SNAPSHOTS = 64;

  struct Snapshot {
    PlayerSnapshot visual;
    render::Color color;
    float elapsed = 0.0f;
  };

  std::vector<Snapshot> snapshots;

  static void drawVisual(render::Canvas2D &canvas,
                         const PlayerSnapshot &visual,
                         const render::Color &color);

public:
  PlayerDashTrail(render::CanvasSpace &space, int order);

  void add(const PlayerSnapshot &visual, const render::Color &color);
  void update(float dt);
  void clear();

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

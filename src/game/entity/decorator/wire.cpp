#include "game/entity/decorator/wire.h"

#include "engine/core/time.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/map/level.h"
#include "game/render/depth.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::math;
using namespace celeste::render;
using namespace celeste::scene;

Wire::Wire(const Vec2 &from, const Vec2 &to, bool above)
    : endOffset(to - from), above(above) {
  this->getTransform().setPosition(from);

  const int seed = static_cast<int>(std::min(from.getX(), to.getX()));
  std::mt19937 random(static_cast<std::mt19937::result_type>(seed));
  std::uniform_real_distribution<float> distribution(0.0f, 4.0f);

  this->phaseX = distribution(random);
  this->phaseY = distribution(random);
}

void Wire::spawn(Level &level, const EntityData &data) {
  if (data.nodes.empty())
    return;

  const Vec2 offset{static_cast<float>(level.getAsset().getX()),
                    static_cast<float>(level.getAsset().getY())};
  const Vec2 from = offset + Vec2{data.x, data.y};
  const Vec2 to = offset + Vec2{data.nodes[0].x, data.nodes[0].y};

  Wire &wire = level.spawn<Wire>(from, to, data.getBool("above"));
  wire.setOrder(level.getRenderOrder() + 1);
}

void Wire::draw(Canvas2D &canvas) {
  Scene *scene = this->getScene();
  const Time *time = scene != nullptr ? scene->getService<Time>() : nullptr;
  const float renderTime = time != nullptr ? time->getElapsed() : 0.0f;

  const Vec2 begin{this->getX(), this->getY()};
  const Vec2 end = begin + this->endOffset;

  const float visualWind = (std::sin(renderTime) + 1.0f) * 0.5f;
  Vec2 control = (begin + end) * 0.5f + Vec2{0.0f, 24.0f};
  control += Vec2{std::sin(this->phaseX + renderTime * 2.0f),
                  std::sin(this->phaseY + renderTime * 2.8f)} *
             (8.0f * visualWind);

  const int depth = static_cast<int>(this->above ? GameDepth::WireAbove
                                                 : GameDepth::WireBelow);
  constexpr Color color = Color::fromHex(0x595866);
  constexpr int segments = 16;

  Vec2 previous = begin;
  for (int i = 1; i <= segments; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(segments);
    const float inverse = 1.0f - t;
    const Vec2 point = begin * (inverse * inverse) +
                       control * (2.0f * inverse * t) + end * (t * t);

    canvas.drawLine(previous.getX(), previous.getY(), point.getX(),
                    point.getY(), 1.0f, color, depth);
    previous = point;
  }
}

} // namespace celeste::game

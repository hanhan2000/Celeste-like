#include "game/effect/curtain_effect.h"

#include "engine/core/easing.h"
#include "engine/render/canvas2d.h"
#include "engine/render/vertex2d.h"

#include <algorithm>
#include <array>
#include <vector>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::math;
using namespace celeste::render;

namespace {

constexpr int VERTEX_COUNT = 192;
constexpr float DESIGN_WIDTH = 1920.0f;
constexpr float DESIGN_HEIGHT = 1080.0f;

Vec2 quadratic(const Vec2 &begin, const Vec2 &control, const Vec2 &end,
               float t) {
  const float inv = 1.0f - t;
  return begin * (inv * inv) + control * (2.0f * inv * t) +
         end * (t * t);
}

} // namespace

CurtainEffect::CurtainEffect(float screenWidth, float screenHeight,
                             bool wipeIn)
    : screenWidth(screenWidth), screenHeight(screenHeight), wipeIn(wipeIn) {
  this->setTopLevel(true);
  this->setLayer(CurtainEffect::LAYER);
  this->setOrder(0);
}

void CurtainEffect::update(double dt) {
  if (this->finished)
    return;

  this->elapsed += static_cast<float>(dt);
  if (this->elapsed >= CurtainEffect::DURATION) {
    this->elapsed = CurtainEffect::DURATION;
    this->finished = true;
  }
}

void CurtainEffect::draw(Canvas2D &canvas) {
  const float percent = this->elapsed / CurtainEffect::DURATION;
  const float amount =
      Easing::cubicInOut(this->wipeIn ? 1.0f - percent : percent);
  const float close = std::min(1.0f, amount / 0.3f);
  const float curve =
      std::max(0.0f, std::min(1.0f, (amount - 0.1f) / 0.9f / 0.9f));

  const Vec2 begin{0.0f, 540.0f * close};
  const Vec2 end{DESIGN_WIDTH * 0.5f, 1592.0f * 0.5f};
  const Vec2 control =
      (begin + end) * 0.5f + Vec2{0.0f, DESIGN_HEIGHT * 0.25f};
  const Vec2 start{896.0f + 200.0f * amount,
                   -350.0f + 256.0f * close};
  const Vec2 point = quadratic(begin, control, end, curve);
  const Vec2 foot{point.getX() + 64.0f * amount, DESIGN_HEIGHT};

  std::array<Vec2, VERTEX_COUNT> left;
  int i = 0;

  left[i++] = {-10.0f, -10.0f};
  left[i++] = {start.getX(), -10.0f};
  left[i++] = start;
  left[i++] = {-10.0f, -10.0f};
  left[i++] = {-10.0f, point.getY()};
  left[i++] = point;
  left[i++] = point;
  left[i++] = {-10.0f, point.getY()};
  left[i++] = {-10.0f, 1090.0f};
  left[i++] = point;
  left[i++] = {-10.0f, 1090.0f};
  left[i++] = {foot.getX(), foot.getY() + 10.0f};

  const int first = i;
  Vec2 value = start;

  while (i < VERTEX_COUNT) {
    const float t = static_cast<float>(i - first) /
                    static_cast<float>(VERTEX_COUNT - first - 3);
    const Vec2 sample =
        quadratic(start,
                  (start + point) * 0.5f + Vec2{0.0f, 384.0f * curve},
                  point, t);

    left[i++] = {-10.0f, -10.0f};
    left[i++] = value;
    left[i++] = sample;
    value = sample;
  }

  const Color black = Color::fromHex(0x000000);
  const float scaleX = this->screenWidth / DESIGN_WIDTH;
  const float scaleY = this->screenHeight / DESIGN_HEIGHT;

  std::vector<Vertex2D> vertices;
  vertices.reserve(VERTEX_COUNT * 2);

  for (int j = 0; j < VERTEX_COUNT; ++j) {
    vertices.push_back(
        {{left[j].getX() * scaleX, left[j].getY() * scaleY}, black});
  }

  for (int j = 0; j < VERTEX_COUNT; ++j) {
    vertices.push_back(
        {{(DESIGN_WIDTH - left[j].getX()) * scaleX,
          left[j].getY() * scaleY},
         black});
  }

  canvas.drawTriangles(vertices, 0);
}

} // namespace celeste::game

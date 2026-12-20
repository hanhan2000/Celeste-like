#include "game/entity/decorator/pavement.h"

#include "engine/render/canvas2d.h"
#include "game/asset/texture_atlas.h"
#include "game/render/depth.h"

#include <cstddef>
#include <random>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;

namespace {

constexpr float TILE_SIZE = 8.0f;

} // namespace

Pavement::Pavement(const Vec2 &position, float width,
                   const TextureAtlas &atlas) {
  this->getTransform().setPosition(position);

  const Subtexture *frame = atlas.get("scenery/car/pavement");
  if (frame == nullptr)
    return;

  const int columns = static_cast<int>(width / TILE_SIZE);
  if (columns <= 0)
    return;

  const int seed = static_cast<int>(position.getX());
  std::mt19937 random(static_cast<std::mt19937::result_type>(seed));
  std::uniform_int_distribution<int> variantDistribution(0, 1);

  this->tiles.reserve(static_cast<std::size_t>(columns));

  for (int i = 0; i < columns; i++) {
    int variant = 0;

    if (i < columns - 2)
      variant = variantDistribution(random);
    else if (i == columns - 2)
      variant = 2;
    else
      variant = 3;

    this->tiles.emplace_back(
        frame->getTexture(), frame->getSourceWidth(), frame->getSourceHeight(),
        TILE_SIZE, frame->getHeight(),
        frame->getX() + static_cast<float>(variant) * TILE_SIZE,
        frame->getY());
  }
}

void Pavement::draw(Canvas2D &canvas) {
  const int depth = static_cast<int>(GameDepth::Pavement);
  const float x = this->getX();
  const float y = this->getY();

  for (std::size_t i = 0; i < this->tiles.size(); i++)
    canvas.draw(this->tiles[i], x + static_cast<float>(i) * TILE_SIZE, y,
                Color::WHITE, depth);
}

} // namespace celeste::game

#include "game/entity/obstacle/cassette_block.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/map/room.h"
#include "game/render/depth.h"

#include <algorithm>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *CASSETTE_ATLAS = "atlases/Gameplay0/index.json";

std::array<Subtexture, 16> sliceFrame(const Subtexture &frame) {
  std::array<Subtexture, 16> tiles;
  for (int row = 0; row < 4; ++row)
    for (int col = 0; col < 4; ++col)
      tiles[static_cast<std::size_t>(row * 4 + col)] = Subtexture(
          frame.getTexture(), 8.0f, 8.0f, 8.0f, 8.0f,
          frame.getX() + static_cast<float>(col) * 8.0f,
          frame.getY() + static_cast<float>(row) * 8.0f);
  return tiles;
}

Color darken(const Color &color, float amount) {
  return Color{color.r * amount, color.g * amount, color.b * amount, color.a};
}

} // namespace

CassetteBlock::CassetteBlock(const Vec2 &position, float width, float height,
                             int index)
    : SolidBlock(position, width, height, "3"), index(index),
      color(CassetteBlock::colorForIndex(index)) {
  this->setActive(false);
}

Color CassetteBlock::colorForIndex(int index) {
  switch (index) {
  case 1:
    return Color::fromHex(0xf049be);
  case 2:
    return Color::fromHex(0xfcdc3a);
  case 3:
    return Color::fromHex(0x38e04e);
  default:
    return Color::fromHex(0x49aaf0);
  }
}

void CassetteBlock::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  CassetteBlock &block = room.spawn<CassetteBlock>(
      position, data.width, data.height, data.getInt("index", 0));
  block.setOrder(room.getRenderOrder() + 9000);
}

void CassetteBlock::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  TextureAtlas *atlas =
      scene->getAssets().load<TextureAtlas>(CASSETTE_ATLAS);
  if (atlas == nullptr)
    return;

  if (const Subtexture *solid = atlas->get("objects/cassetteblock/solid"))
    this->solidTiles = sliceFrame(*solid);

  for (int i = 0; i < 4; ++i) {
    const std::string name =
        std::string("objects/cassetteblock/pressed0") +
        static_cast<char>('0' + i);
    if (const Subtexture *pressed = atlas->get(name))
      this->pressedTiles[static_cast<std::size_t>(i)] = sliceFrame(*pressed);
  }
}

void CassetteBlock::setActive(bool active) {
  this->active = active;
  this->setSolid(active);
}

void CassetteBlock::draw(Canvas2D &canvas) {
  const Vec2 size = this->body->getBoundsSize();
  const int cols = std::max(1, static_cast<int>(size.getX() / 8.0f));
  const int rows = std::max(1, static_cast<int>(size.getY() / 8.0f));
  const std::array<Subtexture, 16> &tiles =
      this->active ? this->solidTiles
                   : this->pressedTiles[static_cast<std::size_t>(
                         std::clamp(this->index, 0, 3))];
  const Color tint =
      this->active ? this->color : darken(this->color, 0.6f);
  const int depth = static_cast<int>(GameDepth::MapForegroundTerrain) - 1;

  for (int row = 0; row < rows; ++row) {
    for (int col = 0; col < cols; ++col) {
      const int tx = col == 0 ? 0 : (col == cols - 1 ? 2 : 1);
      const int ty = row == 0 ? 0 : (row == rows - 1 ? 2 : 1);
      const Subtexture &tile =
          tiles[static_cast<std::size_t>(ty * 4 + tx)];
      if (tile.isEmpty())
        continue;

      canvas.draw(tile,
                  this->renderPosition.getX() + static_cast<float>(col) * 8.0f,
                  this->renderPosition.getY() + static_cast<float>(row) * 8.0f,
                  tint, depth);
    }
  }
}

} // namespace celeste::game

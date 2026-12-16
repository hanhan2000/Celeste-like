#include "game/scene/level_painter.h"

#include <cstddef>
#include <string>

bool LevelPainter::load(AssetManager &assetManager, const Level &level,
                        const SpriteAtlas &atlas) {
  this->level = &level;

  Autotiler foreground;
  if (!foreground.load(assetManager, "tilesets/tilesets.json", "foreground"))
    return false;

  Autotiler background;
  if (!background.load(assetManager, "tilesets/tilesets.json", "background"))
    return false;

  this->foregroundTiles = foreground.generate(level, level.getSolidCells());
  this->backgroundTiles =
      background.generate(level, level.getBackgroundCells());

  const Subtexture *sceneryFrame = atlas.get("tilesets/scenery");
  if (sceneryFrame != nullptr) {
    this->backgroundScenery =
        this->buildScenery(level.getBackgroundScenery(), *sceneryFrame);
    this->foregroundScenery =
        this->buildScenery(level.getForegroundScenery(), *sceneryFrame);
  } else {
    this->backgroundScenery = Scenery{};
    this->foregroundScenery = Scenery{};
  }

  this->backgroundDecals =
      this->buildDecals(level.getBackgroundDecals(), atlas);
  this->foregroundDecals =
      this->buildDecals(level.getForegroundDecals(), atlas);

  return true;
}

LevelPainter::Scenery LevelPainter::buildScenery(
    const SceneryLayerData &layer, const Subtexture &atlasFrame) const {
  if (layer.cols <= 0 || layer.rows <= 0)
    return Scenery{};

  const int columns = static_cast<int>(atlasFrame.getWidth() / 8.0f);
  const int rows = static_cast<int>(atlasFrame.getHeight() / 8.0f);
  if (columns <= 0 || rows <= 0)
    return Scenery{};

  Scenery result;
  result.cols = layer.cols;
  result.rows = layer.rows;
  result.tiles.resize(static_cast<size_t>(layer.cols) * layer.rows);

  for (int row = 0; row < layer.rows; ++row) {
    for (int col = 0; col < layer.cols; ++col) {
      const size_t i = static_cast<size_t>(row) * layer.cols + col;
      if (i >= layer.tiles.size())
        continue;

      const int index = layer.tiles[i];
      if (index < 0)
        continue;

      const int tileCol = index % columns;
      const int tileRow = index / columns;
      if (tileRow >= rows)
        continue;

      result.tiles[i] = Subtexture(
          atlasFrame.getTexture(), atlasFrame.getSourceWidth(),
          atlasFrame.getSourceHeight(), 8.0f, 8.0f,
          atlasFrame.getX() + static_cast<float>(tileCol) * 8.0f,
          atlasFrame.getY() + static_cast<float>(tileRow) * 8.0f);
    }
  }

  return result;
}

std::vector<LevelPainter::Decal> LevelPainter::buildDecals(
    const std::vector<DecalData> &decals, const SpriteAtlas &atlas) const {
  std::vector<Decal> result;
  result.reserve(decals.size());

  for (const DecalData &data : decals) {
    const Subtexture *frame = atlas.get(std::string("decals/") + data.texture);
    if (frame == nullptr)
      continue;

    result.push_back({*frame, data.x, data.y, data.scaleX, data.scaleY});
  }

  return result;
}

void LevelPainter::drawTiles(Paint &paint, int cols, int rows,
                             const std::vector<Subtexture> &tiles,
                             float originX, float originY) const {
  if (cols <= 0 || rows <= 0 ||
      tiles.size() < static_cast<size_t>(cols) * rows)
    return;

  for (int row = 0; row < rows; ++row) {
    for (int col = 0; col < cols; ++col) {
      const Subtexture &tile = tiles[static_cast<size_t>(row) * cols + col];
      if (tile.isEmpty())
        continue;

      paint.draw(tile, originX + static_cast<float>(col) * 8.0f,
                 originY + static_cast<float>(row) * 8.0f);
    }
  }
}

void LevelPainter::drawDecals(Paint &paint, const std::vector<Decal> &decals,
                              float originX, float originY) const {
  for (const Decal &decal : decals) {
    if (decal.scaleX == 0.0f || decal.scaleY == 0.0f)
      continue;

    paint.push(originX + decal.x, originY + decal.y, decal.scaleX,
               decal.scaleY);
    paint.draw(decal.frame, -decal.frame.getSourceWidth() * 0.5f,
               -decal.frame.getSourceHeight() * 0.5f);
    paint.pop();
  }
}

void LevelPainter::drawBackground(Paint &paint) const {
  if (this->level == nullptr)
    return;

  const float originX = static_cast<float>(this->level->getX());
  const float originY = static_cast<float>(this->level->getY());

  this->drawTiles(paint, this->backgroundTiles.cols,
                  this->backgroundTiles.rows, this->backgroundTiles.tiles,
                  originX, originY);
  this->drawTiles(paint, this->backgroundScenery.cols,
                  this->backgroundScenery.rows, this->backgroundScenery.tiles,
                  originX, originY);
  this->drawDecals(paint, this->backgroundDecals, originX, originY);
}

void LevelPainter::drawForeground(Paint &paint) const {
  if (this->level == nullptr)
    return;

  const float originX = static_cast<float>(this->level->getX());
  const float originY = static_cast<float>(this->level->getY());

  this->drawTiles(paint, this->foregroundTiles.cols,
                  this->foregroundTiles.rows, this->foregroundTiles.tiles,
                  originX, originY);
  this->drawTiles(paint, this->foregroundScenery.cols,
                  this->foregroundScenery.rows, this->foregroundScenery.tiles,
                  originX, originY);
  this->drawDecals(paint, this->foregroundDecals, originX, originY);
}

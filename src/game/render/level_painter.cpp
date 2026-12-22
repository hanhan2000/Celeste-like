#include "game/render/level_painter.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas_space.h"
#include "game/render/depth.h"

#include <cmath>
#include <cstddef>
#include <random>
#include <string>
#include <utility>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::render;

bool LevelPainter::load(AssetScope &assets, const LevelAsset &level,
                        const TextureAtlas &atlas) {
  this->level = &level;
  this->elapsed = 0.0f;

  Autotiler foreground;
  if (!foreground.load(assets, "tilesets/tilesets.json", "foreground"))
    return false;

  Autotiler background;
  if (!background.load(assets, "tilesets/tilesets.json", "background"))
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

LevelPainter::Scenery
LevelPainter::buildScenery(const SceneryLayerData &layer,
                           const Subtexture &atlasFrame) const {
  if (layer.cols <= 0 || layer.rows <= 0)
    return Scenery{};

  // 图集帧的 w/h 可能裁掉了透明边，tile 网格按逻辑帧尺寸计算
  const int columns = static_cast<int>(atlasFrame.getSourceWidth() / 8.0f);
  const int rows = static_cast<int>(atlasFrame.getSourceHeight() / 8.0f);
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
      if (tileCol >= columns || tileRow >= rows)
        continue;

      const float tileX =
          atlasFrame.getX() + static_cast<float>(tileCol) * 8.0f;
      const float tileY =
          atlasFrame.getY() + static_cast<float>(tileRow) * 8.0f;

      if (tileX + 8.0f > atlasFrame.getX() + atlasFrame.getWidth() ||
          tileY + 8.0f > atlasFrame.getY() + atlasFrame.getHeight())
        continue;

      result.tiles[i] =
          Subtexture(atlasFrame.getTexture(), atlasFrame.getSourceWidth(),
                     atlasFrame.getSourceHeight(), 8.0f, 8.0f, tileX, tileY);
    }
  }

  return result;
}

std::vector<LevelPainter::Decal>
LevelPainter::buildDecals(const std::vector<DecalData> &decals,
                          const TextureAtlas &atlas) const {
  std::vector<Decal> result;
  result.reserve(decals.size());

  std::mt19937 random(0);
  std::uniform_real_distribution<float> phaseDistribution(0.0f, 1.0f);

  for (const DecalData &data : decals) {
    const std::string name =
        TextureAtlas::normalize(std::string("decals/") + data.texture);
    const Subtexture *frame = atlas.get(name);
    if (frame == nullptr)
      continue;

    Decal decal;
    decal.frame = *frame;
    decal.x = data.x;
    decal.y = data.y;
    decal.scaleX = data.scaleX;
    decal.scaleY = data.scaleY;

    decal.sway =
        name == "decals/generic/grass_a" || name == "decals/generic/grass_b" ||
        name == "decals/generic/grass_c" || name == "decals/generic/grass_d";

    if (decal.sway) {
      decal.phase = phaseDistribution(random);

      const int rows = static_cast<int>(frame->getHeight());
      decal.slices.reserve(static_cast<size_t>(rows));

      for (int row = 0; row < rows; ++row)
        decal.slices.emplace_back(frame->getTexture(), frame->getSourceWidth(),
                                  frame->getSourceHeight(), frame->getWidth(),
                                  1.0f, frame->getX(),
                                  frame->getY() + static_cast<float>(row));
    }

    result.push_back(std::move(decal));
  }

  return result;
}

void LevelPainter::drawTiles(Canvas2D &canvas, int cols, int rows,
                             const std::vector<Subtexture> &tiles,
                             float originX, float originY, int depth) const {
  if (cols <= 0 || rows <= 0 || tiles.size() < static_cast<size_t>(cols) * rows)
    return;

  for (int row = 0; row < rows; ++row) {
    for (int col = 0; col < cols; ++col) {
      const Subtexture &tile = tiles[static_cast<size_t>(row) * cols + col];
      if (tile.isEmpty())
        continue;

      canvas.draw(tile, originX + static_cast<float>(col) * 8.0f,
                 originY + static_cast<float>(row) * 8.0f, Color::WHITE, depth);
    }
  }
}

void LevelPainter::drawDecals(Canvas2D &canvas, const std::vector<Decal> &decals,
                              float originX, float originY, int depth) const {
  for (const Decal &decal : decals) {
    if (decal.scaleX == 0.0f || decal.scaleY == 0.0f)
      continue;

    canvas.push(originX + decal.x, originY + decal.y, decal.scaleX,
               decal.scaleY);

    if (!decal.sway) {
      canvas.draw(decal.frame, -decal.frame.getSourceWidth() * 0.5f,
                 -decal.frame.getSourceHeight() * 0.5f, Color::WHITE, depth);
      canvas.pop();
      continue;
    }

    // 原版 Decal.MakeBanner 的草丛参数
    constexpr float swaySpeed = 2.0f;
    constexpr float swayAmplitude = 2.0f;
    constexpr float swayOffset = -2.0f;
    constexpr float swayRowPhase = 0.05f;

    const float frameWidth = decal.frame.getSourceWidth();
    const float frameHeight = decal.frame.getSourceHeight();
    const float offsetX = decal.frame.getOffsetX();
    const float offsetY = decal.frame.getOffsetY();
    const float left = -frameWidth * 0.5f + offsetX;
    const float top = -frameHeight * 0.5f + offsetY;

    for (size_t row = 0; row < decal.slices.size(); ++row) {
      const float logicalRow = offsetY + static_cast<float>(row);
      const float weight = 1.0f - logicalRow / frameHeight;
      const float dx = std::sin((decal.phase + this->elapsed) * swaySpeed +
                                logicalRow * swayRowPhase) *
                           weight * swayAmplitude +
                       weight * swayOffset;

      // 风偏移保持世界方向，镜像草也保持向左摆
      canvas.draw(decal.slices[row], left + dx / decal.scaleX,
                 top + static_cast<float>(row), Color::WHITE, depth);
    }

    canvas.pop();
  }
}

void LevelPainter::update(double dt) {
  this->elapsed += static_cast<float>(dt);
}

void LevelPainter::drawBackground(Canvas2D &canvas) const {
  if (this->level == nullptr)
    return;

  const float originX = static_cast<float>(this->level->getX());
  const float originY = static_cast<float>(this->level->getY());

  this->drawTiles(canvas, this->backgroundTiles.cols, this->backgroundTiles.rows,
                  this->backgroundTiles.tiles, originX, originY,
                  static_cast<int>(GameDepth::MapBackgroundTerrain));
  this->drawTiles(canvas, this->backgroundScenery.cols,
                  this->backgroundScenery.rows, this->backgroundScenery.tiles,
                  originX, originY,
                  static_cast<int>(GameDepth::MapBackgroundTerrain));
  this->drawDecals(canvas, this->backgroundDecals, originX, originY,
                   static_cast<int>(GameDepth::MapBackgroundDecals));
}

void LevelPainter::drawForeground(Canvas2D &canvas) const {
  if (this->level == nullptr)
    return;

  const float originX = static_cast<float>(this->level->getX());
  const float originY = static_cast<float>(this->level->getY());

  this->drawTiles(canvas, this->foregroundTiles.cols, this->foregroundTiles.rows,
                  this->foregroundTiles.tiles, originX, originY,
                  static_cast<int>(GameDepth::MapForegroundTerrain));
  this->drawTiles(canvas, this->foregroundScenery.cols,
                  this->foregroundScenery.rows, this->foregroundScenery.tiles,
                  originX, originY,
                  static_cast<int>(GameDepth::MapForegroundTerrain));
  this->drawDecals(canvas, this->foregroundDecals, originX, originY,
                   static_cast<int>(GameDepth::MapForegroundDecals));
}

LevelPainterLayer::LevelPainterLayer(LevelPainter &painter,
                                     CanvasSpace &space, bool foreground,
                                     int order)
    : painter(painter), foreground(foreground) {
  this->setOrder(order);
  this->attach(space);
}

void LevelPainterLayer::draw(Canvas2D &canvas) {
  if (this->foreground)
    this->painter.drawForeground(canvas);
  else
    this->painter.drawBackground(canvas);
}

} // namespace celeste::game

#pragma once

#include "engine/render/texture.h"
#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "game/asset/autotiler.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"

#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::game {

class LevelPainter {
private:
  struct Scenery {
    int cols = 0;
    int rows = 0;
    std::vector<render::Subtexture> tiles;
  };

  struct Decal {
    render::Subtexture frame;
    float x = 0.0f;
    float y = 0.0f;
    float scaleX = 1.0f;
    float scaleY = 1.0f;

    bool sway = false;
    float phase = 0.0f;
    std::vector<render::Subtexture> slices;
  };

  const LevelAsset *level = nullptr;
  float elapsed = 0.0f;

  Autotiler::TileMap backgroundTiles;
  Autotiler::TileMap foregroundTiles;

  Scenery backgroundScenery;
  Scenery foregroundScenery;

  std::vector<Decal> backgroundDecals;
  std::vector<Decal> foregroundDecals;

  Scenery buildScenery(const SceneryLayerData &layer,
                       const render::Subtexture &atlasFrame) const;

  std::vector<Decal> buildDecals(const std::vector<DecalData> &decals,
                                 const TextureAtlas &atlas) const;

  void drawTiles(render::Canvas2D &canvas, int cols, int rows,
                 const std::vector<render::Subtexture> &tiles, float originX,
                 float originY, int depth) const;

  void drawDecals(render::Canvas2D &canvas, const std::vector<Decal> &decals,
                  float originX, float originY, int depth) const;

public:
  bool load(asset::AssetScope &assets, const LevelAsset &level,
            const TextureAtlas &atlas);

  void update(double dt);

  void drawBackground(render::Canvas2D &canvas) const;
  void drawForeground(render::Canvas2D &canvas) const;
};

// 把同一个 LevelPainter 的背景/前景内容分别挂到不同渲染层。
class LevelPainterLayer final : public render::CanvasItem {
private:
  LevelPainter &painter;
  bool foreground = false;

public:
  LevelPainterLayer(LevelPainter &painter, render::CanvasSpace &space,
                    bool foreground, int order);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

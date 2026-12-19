#pragma once

#include "engine/asset/texture.h"
#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "game/asset/autotiler.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"

#include <vector>

class AssetScope;

class LevelPainter : public CanvasItem {
private:
  struct Scenery {
    int cols = 0;
    int rows = 0;
    std::vector<Subtexture> tiles;
  };

  struct Decal {
    Subtexture frame;
    float x = 0.0f;
    float y = 0.0f;
    float scaleX = 1.0f;
    float scaleY = 1.0f;

    bool sway = false;
    float phase = 0.0f;
    std::vector<Subtexture> slices;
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
                       const Subtexture &atlasFrame) const;

  std::vector<Decal> buildDecals(const std::vector<DecalData> &decals,
                                 const TextureAtlas &atlas) const;

  void drawTiles(Canvas2D &canvas, int cols, int rows,
                 const std::vector<Subtexture> &tiles, float originX,
                 float originY, int depth) const;

  void drawDecals(Canvas2D &canvas, const std::vector<Decal> &decals,
                  float originX, float originY, int depth) const;

public:
  bool load(AssetScope &assets, const LevelAsset &level,
            const TextureAtlas &atlas);

  void update(double dt);

  void draw(Canvas2D &canvas) override;
};

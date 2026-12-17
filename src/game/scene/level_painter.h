#pragma once

#include "engine/asset/texture.h"
#include "engine/render/paint.h"
#include "game/asset/autotiler.h"
#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"

#include <vector>

class LevelPainter {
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

  const Level *level = nullptr;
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

  void drawTiles(Paint &paint, int cols, int rows,
                 const std::vector<Subtexture> &tiles, float originX,
                 float originY, int depth) const;

  void drawDecals(Paint &paint, const std::vector<Decal> &decals, float originX,
                  float originY, int depth) const;

public:
  bool load(AssetManager &assetManager, const Level &level,
            const TextureAtlas &atlas);

  void update(double dt);

  void drawBackground(Paint &paint) const;

  void drawForeground(Paint &paint) const;
};

#pragma once

#include "engine/core/camera.h"
#include "engine/render/paint.h"
#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"

#include <vector>

class BackdropPainter {
private:
  struct Layer {
    Subtexture frame;

    float x = 0.0f;
    float y = 0.0f;

    float scrollX = 0.0f;
    float scrollY = 0.0f;

    float alpha = 1.0f;

    bool loopX = false;
    bool loopY = false;
  };

  std::vector<Layer> backgrounds;
  std::vector<Layer> foregrounds;

  static float wrap(float value, float period);

  void drawLayers(Paint &paint, const Camera2D &camera,
                  const std::vector<Layer> &layers, int depth) const;

public:
  bool load(const std::vector<StyleLayerData> &backgrounds,
            const std::vector<StyleLayerData> &foregrounds,
            const TextureAtlas &atlas);

  void drawBackgrounds(Paint &paint, const Camera2D &camera) const;

  void drawForegrounds(Paint &paint, const Camera2D &camera) const;
};

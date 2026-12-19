#pragma once

#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/render_view.h"
#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"

#include <vector>

class BackdropPainter : public CanvasItem {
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

  void drawLayers(Canvas2D &canvas, const View2D &view,
                  const std::vector<Layer> &layers, int depth) const;

public:
  BackdropPainter();

  bool load(const std::vector<StyleLayerData> &backgrounds,
            const std::vector<StyleLayerData> &foregrounds,
            const TextureAtlas &atlas);

  void draw(Canvas2D &canvas) override;
};

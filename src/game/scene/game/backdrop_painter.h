#pragma once

#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/render_view.h"
#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/scene/game/backdrop_context.h"
#include "game/scene/game/snow_backdrop.h"

#include <variant>
#include <vector>

namespace celeste::game {

class BackdropPainter : public render::CanvasItem {
private:
  struct Layer {
    render::Subtexture frame;

    float x = 0.0f;
    float y = 0.0f;

    float scrollX = 0.0f;
    float scrollY = 0.0f;

    float alpha = 1.0f;
    float speedX = 0.0f;
    float speedY = 0.0f;

    bool loopX = false;
    bool loopY = false;
    bool additive = false;
  };

  using Entry = std::variant<Layer, SnowBackdrop>;

  std::vector<Entry> backgrounds;
  std::vector<Entry> foregrounds;
  bool foreground = false;
  float elapsed = 0.0f;

  static float wrap(float value, float period);

  void drawLayers(render::Canvas2D &canvas, const render::View2D &view,
                  const std::vector<Entry> &layers, int depth) const;

public:
  explicit BackdropPainter(bool foreground = false);

  bool load(const std::vector<StyleLayerData> &backgrounds,
            const std::vector<StyleLayerData> &foregrounds,
            const TextureAtlas &atlas,
            const TextureAtlas *extraAtlas = nullptr);

  void update(float dt, const BackdropContext &context);

  void setSnowAlpha(float alpha);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

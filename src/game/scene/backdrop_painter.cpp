#include "game/scene/backdrop_painter.h"

#include "game/render/depth.h"

#include <cmath>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;

BackdropPainter::BackdropPainter(bool foreground)
    : foreground(foreground) {
  this->setTopLevel(true);
  this->setSnapToRenderTarget(true);
}

bool BackdropPainter::load(const std::vector<StyleLayerData> &backgroundData,
                           const std::vector<StyleLayerData> &foregroundData,
                           const TextureAtlas &atlas) {
  auto loadLayers = [&atlas](const std::vector<StyleLayerData> &data,
                             std::vector<Layer> &layers) {
    layers.clear();

    for (const StyleLayerData &item : data) {
      const Subtexture *frame = atlas.get(item.texture);
      if (frame == nullptr)
        continue;

      layers.push_back({*frame, item.x, item.y, item.scrollX, item.scrollY,
                        item.alpha, item.loopX, item.loopY});
    }
  };

  loadLayers(backgroundData, this->backgrounds);
  loadLayers(foregroundData, this->foregrounds);

  return true;
}

float BackdropPainter::wrap(float value, float period) {
  value = std::fmod(value, period);
  if (value < 0.0f)
    value += period;

  return value;
}

void BackdropPainter::draw(Canvas2D &canvas) {
  const View2D &view = canvas.getView();

  if (this->foreground)
    this->drawLayers(canvas, view, this->foregrounds,
                     static_cast<int>(GameDepth::BackdropForeground));
  else
    this->drawLayers(canvas, view, this->backgrounds,
                     static_cast<int>(GameDepth::BackdropBackground));
}

void BackdropPainter::drawLayers(Canvas2D &canvas, const View2D &view,
                                 const std::vector<Layer> &layers,
                                 int depth) const {
  const Vec2 &cameraPosition = view.position;
  const Vec2 &viewSize = view.size;
  const float viewWidth = viewSize.getX();
  const float viewHeight = viewSize.getY();

  if (viewWidth <= 0.0f || viewHeight <= 0.0f)
    return;

  const float cameraX = cameraPosition.getX();
  const float cameraY = cameraPosition.getY();

  for (const Layer &layer : layers) {
    if (layer.alpha <= 0.0f || layer.frame.isEmpty())
      continue;

    const float frameWidth = layer.frame.getSourceWidth();
    const float frameHeight = layer.frame.getSourceHeight();
    if (frameWidth <= 0.0f || frameHeight <= 0.0f)
      continue;

    float x = layer.x - cameraX * layer.scrollX;
    float y = layer.y - cameraY * layer.scrollY;

    if (layer.loopX)
      x = BackdropPainter::wrap(x, frameWidth) - frameWidth;
    if (layer.loopY)
      y = BackdropPainter::wrap(y, frameHeight) - frameHeight;

    for (float drawY = y; drawY < viewHeight; drawY += frameHeight) {
      for (float drawX = x; drawX < viewWidth; drawX += frameWidth) {
        canvas.draw(layer.frame, drawX, drawY,
                    Color::WHITE.withAlpha(layer.alpha), depth);

        if (!layer.loopX)
          break;
      }

      if (!layer.loopY)
        break;
    }
  }
}

} // namespace celeste::game

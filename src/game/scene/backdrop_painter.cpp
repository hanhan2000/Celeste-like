#include "game/scene/backdrop_painter.h"

#include "game/render/depth.h"

#include <cmath>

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

void BackdropPainter::drawBackgrounds(Paint &paint,
                                      const Camera2D &camera) const {
  this->drawLayers(paint, camera, this->backgrounds,
                   static_cast<int>(GameDepth::BackdropBackground));
}

void BackdropPainter::drawForegrounds(Paint &paint,
                                      const Camera2D &camera) const {
  this->drawLayers(paint, camera, this->foregrounds,
                   static_cast<int>(GameDepth::BackdropForeground));
}

void BackdropPainter::drawLayers(Paint &paint, const Camera2D &camera,
                                 const std::vector<Layer> &layers,
                                 int depth) const {
  const Vec2 &cameraPosition = camera.getPosition();
  const Vec2 &viewSize = camera.getViewSize();
  const float viewWidth = viewSize.getX();
  const float viewHeight = viewSize.getY();

  if (viewWidth <= 0.0f || viewHeight <= 0.0f)
    return;

  const float cameraX = std::floor(cameraPosition.getX());
  const float cameraY = std::floor(cameraPosition.getY());

  for (const Layer &layer : layers) {
    if (layer.alpha <= 0.0f || layer.frame.isEmpty())
      continue;

    const float frameWidth = layer.frame.getSourceWidth();
    const float frameHeight = layer.frame.getSourceHeight();
    if (frameWidth <= 0.0f || frameHeight <= 0.0f)
      continue;

    float x = std::floor(layer.x - cameraX * layer.scrollX);
    float y = std::floor(layer.y - cameraY * layer.scrollY);

    if (layer.loopX)
      x = BackdropPainter::wrap(x, frameWidth) - frameWidth;
    if (layer.loopY)
      y = BackdropPainter::wrap(y, frameHeight) - frameHeight;

    for (float drawY = y; drawY < viewHeight; drawY += frameHeight) {
      for (float drawX = x; drawX < viewWidth; drawX += frameWidth) {
        paint.draw(layer.frame, drawX, drawY, 1.0f, 1.0f, 1.0f, layer.alpha,
                   depth);

        if (!layer.loopX)
          break;
      }

      if (!layer.loopY)
        break;
    }
  }
}

#include "game/scene/game/backdrop_painter.h"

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
                           const TextureAtlas &atlas,
                           const TextureAtlas *extraAtlas) {
  auto loadEntries = [&atlas, extraAtlas](
                         const std::vector<StyleLayerData> &data,
                         std::vector<Entry> &entries, bool foreground) {
    entries.clear();

    for (const StyleLayerData &item : data) {
      if (item.type == StyleLayerType::Snow) {
        entries.emplace_back(std::in_place_type<SnowBackdrop>, foreground,
                             item.settings);
        continue;
      }

      const Subtexture *frame = atlas.get(item.texture);
      if (frame == nullptr && extraAtlas != nullptr)
        frame = extraAtlas->get(item.texture);
      if (frame == nullptr)
        continue;

      entries.emplace_back(
          std::in_place_type<Layer>,
          Layer{*frame, item.x, item.y, item.scrollX, item.scrollY,
                item.alpha, item.speedX, item.speedY, item.loopX, item.loopY,
                item.blendMode == "additive"});
    }
  };

  loadEntries(backgroundData, this->backgrounds, false);
  loadEntries(foregroundData, this->foregrounds, true);

  return true;
}

float BackdropPainter::wrap(float value, float period) {
  value = std::fmod(value, period);
  if (value < 0.0f)
    value += period;

  return value;
}

void BackdropPainter::update(float dt, const BackdropContext &context) {
  this->elapsed += dt;
  std::vector<Entry> &entries =
      this->foreground ? this->foregrounds : this->backgrounds;

  for (Entry &entry : entries) {
    if (auto *snow = std::get_if<SnowBackdrop>(&entry))
      snow->update(dt, context);
  }
}

void BackdropPainter::setSnowAlpha(float alpha) {
  std::vector<Entry> &entries =
      this->foreground ? this->foregrounds : this->backgrounds;

  for (Entry &entry : entries) {
    if (auto *snow = std::get_if<SnowBackdrop>(&entry))
      snow->setAlpha(alpha);
  }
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
                                 const std::vector<Entry> &layers,
                                 int depth) const {
  const Vec2 &cameraPosition = view.position;
  const Vec2 &viewSize = view.size;
  const float viewWidth = viewSize.getX();
  const float viewHeight = viewSize.getY();

  if (viewWidth <= 0.0f || viewHeight <= 0.0f)
    return;

  const float cameraX = cameraPosition.getX();
  const float cameraY = cameraPosition.getY();

  for (const Entry &entry : layers) {
    if (const auto *snow = std::get_if<SnowBackdrop>(&entry)) {
      snow->draw(canvas, depth);
      continue;
    }

    const Layer &layer = std::get<Layer>(entry);

    if (layer.alpha <= 0.0f || layer.frame.isEmpty())
      continue;

    const float frameWidth = layer.frame.getSourceWidth();
    const float frameHeight = layer.frame.getSourceHeight();
    if (frameWidth <= 0.0f || frameHeight <= 0.0f)
      continue;

    float x = layer.x - cameraX * layer.scrollX + this->elapsed * layer.speedX;
    float y = layer.y - cameraY * layer.scrollY + this->elapsed * layer.speedY;

    if (layer.loopX)
      x = BackdropPainter::wrap(x, frameWidth) - frameWidth;
    if (layer.loopY)
      y = BackdropPainter::wrap(y, frameHeight) - frameHeight;

    const Color color =
        layer.additive
            ? Color{layer.alpha, layer.alpha, layer.alpha, layer.alpha}
            : Color::WHITE.withAlpha(layer.alpha);

    if (layer.additive)
      canvas.setBlendMode(BlendMode::Additive);

    for (float drawY = y; drawY < viewHeight; drawY += frameHeight) {
      for (float drawX = x; drawX < viewWidth; drawX += frameWidth) {
        canvas.draw(layer.frame, drawX, drawY, color, depth);

        if (!layer.loopX)
          break;
      }

      if (!layer.loopY)
        break;
    }

    if (layer.additive)
      canvas.setBlendMode(BlendMode::Alpha);
  }
}

} // namespace celeste::game

#include "engine/render/view_raster.h"

#include "engine/render/render_frame.h"

#include <algorithm>
#include <cmath>

namespace celeste::render {

namespace {

void resolveBaseSize(const ViewportConfig &viewport, ViewRenderMode mode,
                     float renderScale, const PixelRect *presentRect,
                     int &width, int &height) {
  width = 0;
  height = 0;
  if (viewport.width <= 0 || viewport.height <= 0)
    return;

  if (mode == ViewRenderMode::PRESENTATION) {
    if (presentRect == nullptr)
      return;
    width = std::max(1, static_cast<int>(std::lround(presentRect->width)));
    height = std::max(1, static_cast<int>(std::lround(presentRect->height)));
    return;
  }

  const float scale =
      mode == ViewRenderMode::FIXED_SCALE ? renderScale : 1.0f;
  if (scale <= 0.0f)
    return;

  width = std::max(
      1, static_cast<int>(std::lround(
             static_cast<float>(viewport.width) * scale)));
  height = std::max(
      1, static_cast<int>(std::lround(
             static_cast<float>(viewport.height) * scale)));
}

bool groupHas3D(const RenderGroup &group) {
  for (const ViewLayer &layer : group.layers) {
    if (layer.source == ViewLayerSource::Scene3D)
      return true;
  }
  return false;
}

bool groupHas3D(const RenderGroupPacket &group) {
  for (const ViewLayerPacket &layer : group.layers) {
    if (layer.scene3D)
      return true;
  }
  return false;
}

ViewRaster buildViewRaster(const ViewportConfig &viewport,
                           const RenderGroupPresentation &presentation,
                           const View2D &renderView, bool has3D,
                           const PixelRect *presentRect) {
  ViewRaster raster;
  raster.view = renderView;
  raster.rasterView = renderView;
  raster.extractionView = renderView;

  resolveBaseSize(viewport, presentation.renderMode,
                  presentation.renderScale, presentRect, raster.baseWidth,
                  raster.baseHeight);
  if (raster.baseWidth <= 0 || raster.baseHeight <= 0 ||
      renderView.size.getX() <= 0.0f || renderView.size.getY() <= 0.0f)
    return raster;

  raster.pixelSize = {
      renderView.size.getX() / static_cast<float>(raster.baseWidth),
      renderView.size.getY() / static_cast<float>(raster.baseHeight),
  };

  if (presentation.pixelSnap) {
    raster.rasterView.position = {
        std::floor(renderView.position.getX() / raster.pixelSize.getX()) *
            raster.pixelSize.getX(),
        std::floor(renderView.position.getY() / raster.pixelSize.getY()) *
            raster.pixelSize.getY(),
    };
  }

  raster.subpixel = presentation.subpixelPresent && !has3D &&
                    presentation.renderMode == ViewRenderMode::LOGICAL &&
                    presentation.pixelSnap &&
                    presentation.filter == ViewportConfig::Filter::NEAREST;
  raster.targetWidth = raster.baseWidth + (raster.subpixel ? 1 : 0);
  raster.targetHeight = raster.baseHeight + (raster.subpixel ? 1 : 0);

  if (raster.subpixel) {
    raster.extractionView.position = raster.rasterView.position;
    raster.extractionView.size = {
        static_cast<float>(raster.targetWidth) * raster.pixelSize.getX(),
        static_cast<float>(raster.targetHeight) * raster.pixelSize.getY(),
    };
  }

  return raster;
}

float quantizeSourceOffset(float residualPixels, float outputScale) {
  if (residualPixels <= 0.0f || outputScale <= 0.0f)
    return 0.0f;

  // 量化到输出像素，同时不超过 1 个目标像素，保证采样窗口落在 overscan 内。
  const float maxOutputPixels = std::floor(outputScale);
  const float outputPixels =
      std::clamp(std::round(residualPixels * outputScale), 0.0f,
                 maxOutputPixels);
  return outputPixels / outputScale;
}

}

ViewRaster resolveViewRaster(const WorldView &view, const RenderGroup &group,
                             const View2D &renderView,
                             const PixelRect *presentRect) {
  return buildViewRaster(view.viewport, group.presentation, renderView,
                         groupHas3D(group), presentRect);
}

ViewRaster resolveViewRaster(const ViewPacket &view,
                             const RenderGroupPacket &group,
                             const PixelRect *presentRect) {
  return buildViewRaster(view.viewport, group.presentation, view.view2D,
                         groupHas3D(group), presentRect);
}

ViewPresent resolveViewPresent(const ViewPacket &view,
                               const ViewRaster &raster,
                               const PixelRect &destination) {
  ViewPresent present;
  present.destination = destination;
  if (destination.width <= 0.0f || destination.height <= 0.0f ||
      raster.baseWidth <= 0 || raster.baseHeight <= 0 ||
      raster.targetWidth <= 0 || raster.targetHeight <= 0)
    return present;

  float sourceX = 0.0f;
  float sourceY = 0.0f;
  float sourceWidth = static_cast<float>(raster.baseWidth);
  float sourceHeight = static_cast<float>(raster.baseHeight);

  const float zoom = view.zoom.scale;
  if (zoom > 1.0f && raster.view.size.getX() > 0.0f &&
      raster.view.size.getY() > 0.0f) {
    const float focusX =
        view.zoom.focus.getX() / raster.view.size.getX() *
        static_cast<float>(raster.baseWidth);
    const float focusY =
        view.zoom.focus.getY() / raster.view.size.getY() *
        static_cast<float>(raster.baseHeight);

    sourceWidth = static_cast<float>(raster.baseWidth) / zoom;
    sourceHeight = static_cast<float>(raster.baseHeight) / zoom;

    const float targetZoom = view.zoom.targetScale;
    if (targetZoom > 1.0f) {
      const float originScaleX =
          (targetZoom * focusX -
           static_cast<float>(raster.baseWidth) * 0.5f) /
          (targetZoom - 1.0f);
      const float originScaleY =
          (targetZoom * focusY -
           static_cast<float>(raster.baseHeight) * 0.5f) /
          (targetZoom - 1.0f);
      sourceX = originScaleX * (zoom - 1.0f) / zoom;
      sourceY = originScaleY * (zoom - 1.0f) / zoom;
    }

    sourceX = std::clamp(
        sourceX, 0.0f,
        static_cast<float>(raster.baseWidth) - sourceWidth);
    sourceY = std::clamp(
        sourceY, 0.0f,
        static_cast<float>(raster.baseHeight) - sourceHeight);
  }

  if (raster.subpixel && raster.pixelSize.getX() > 0.0f &&
      raster.pixelSize.getY() > 0.0f) {
    const float residualX =
        (raster.view.position.getX() - raster.rasterView.position.getX()) /
        raster.pixelSize.getX();
    const float residualY =
        (raster.view.position.getY() - raster.rasterView.position.getY()) /
        raster.pixelSize.getY();
    sourceX += quantizeSourceOffset(
        residualX, destination.width / static_cast<float>(raster.baseWidth));
    sourceY += quantizeSourceOffset(
        residualY, destination.height / static_cast<float>(raster.baseHeight));
  }

  present.source = PixelRect{
      sourceX,
      sourceY,
      sourceWidth,
      sourceHeight,
  };
  return present;
}

}

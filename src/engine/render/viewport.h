#pragma once

namespace celeste::render {

struct PixelRect {
  float x = 0.0f;
  float y = 0.0f;
  float width = 0.0f;
  float height = 0.0f;
};

struct NormalizedRect {
  float x = 0.0f;
  float y = 0.0f;
  float width = 1.0f;
  float height = 1.0f;
};

struct ViewportConfig {
  int width = 1920;
  int height = 1080;
  bool pixelSnap = true;

  enum class Fit {
    INTEGER_SCALE,
    CONTINUOUS,
    STRETCH,
  } fit = Fit::CONTINUOUS;

  enum class Filter {
    NEAREST,
    LINEAR,
  } filter = Filter::LINEAR;

  NormalizedRect outputArea{};
};

PixelRect getPresentRect(const ViewportConfig &config,
                         const PixelRect &layout);

} // namespace celeste::render

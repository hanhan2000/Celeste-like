#pragma once

#include "engine/scene/scene_layer.h"

#include <functional>

namespace celeste::asset {
class BitmapFont;
class Subtexture;
}

namespace celeste::scene {
class SceneLayerContext;
}

namespace celeste::game {

class TextureAtlas;

class LogoLayer : public scene::SceneLayer {
private:
  enum class State {
    Hidden,
    Entering,
    Visible,
    Leaving,
  };

  State state = State::Hidden;
  float stateTime = 0.0f;
  float time = 0.0f;

  TextureAtlas *atlas = nullptr;

  const asset::Subtexture *logo = nullptr;
  const asset::Subtexture *wordmark = nullptr;
  const asset::Subtexture *confirmKey = nullptr;
  asset::BitmapFont *versionFont = nullptr;

  std::function<void()> enterHandler;
  std::function<void()> confirmHandler;
  std::function<void(const char *)> soundHandler;
  bool animateEnter = true;

  void handleConfirm();
  void drawReflection(render::Canvas2D &canvas, float logoScale, float alpha) const;

public:
  LogoLayer(std::function<void()> enterHandler,
             std::function<void()> confirmHandler,
             std::function<void(const char *)> soundHandler,
             bool animateEnter = true);
  ~LogoLayer() override;

  bool onLoad(scene::SceneLayerContext &context) override;
  void onEnter() override;
  void onBeginExit() override;
  void update(double dt) override;
  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game

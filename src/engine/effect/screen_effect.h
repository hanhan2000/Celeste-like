#pragma once

#include "engine/render/canvas_item.h"

namespace celeste::asset {
class AssetScope;
}

namespace celeste::effect {

class ScreenEffect : public render::CanvasItem {
public:
  virtual ~ScreenEffect() = default;

  virtual bool open(asset::AssetScope &assets) {
    (void)assets;
    return true;
  }

  virtual void update(double dt) = 0;

protected:
  ScreenEffect() = default;
};

} // namespace celeste::effect

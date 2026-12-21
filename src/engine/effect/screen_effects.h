#pragma once

#include "engine/effect/screen_effect.h"

#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class CanvasSpace;
}

namespace celeste::effect {

class ScreenEffects {
private:
  render::CanvasSpace &space;
  std::vector<std::unique_ptr<ScreenEffect>> effects;

public:
  explicit ScreenEffects(render::CanvasSpace &space) : space(space) {}

  ScreenEffects(const ScreenEffects &) = delete;
  ScreenEffects &operator=(const ScreenEffects &) = delete;

  template <typename T, typename... Args>
  T *add(asset::AssetScope &assets, Args &&...args) {
    static_assert(std::is_base_of_v<ScreenEffect, T>);

    auto effect = std::make_unique<T>(std::forward<Args>(args)...);
    if (!effect->open(assets))
      return nullptr;

    T *raw = effect.get();
    effect->attach(this->space);
    this->effects.push_back(std::move(effect));
    return raw;
  }

  void remove(ScreenEffect &effect);

  void update(double dt);
};

} // namespace celeste::effect

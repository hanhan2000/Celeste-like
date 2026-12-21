#pragma once

#include "engine/core/frame_info.h"
#include "engine/render/render_view.h"

#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace celeste::render {

// 相机表现效果只修改渲染用的视图，不改逻辑相机。
class CameraEffect {
public:
  virtual ~CameraEffect() = default;

  virtual void update(const core::FrameInfo &frame) = 0;

  virtual void apply(View2D &view, ViewZoom &zoom) const = 0;
};

// 每个 View 持有自己的效果栈，多相机之间互相独立。
class CameraEffectStack {
private:
  std::vector<std::unique_ptr<CameraEffect>> effects;

public:
  CameraEffectStack() = default;
  CameraEffectStack(const CameraEffectStack &) = delete;
  CameraEffectStack &operator=(const CameraEffectStack &) = delete;
  CameraEffectStack(CameraEffectStack &&) noexcept = default;
  CameraEffectStack &operator=(CameraEffectStack &&) noexcept = default;

  template <typename T, typename... Args> T &add(Args &&...args) {
    static_assert(std::is_base_of_v<CameraEffect, T>);

    auto effect = std::make_unique<T>(std::forward<Args>(args)...);
    T *raw = effect.get();
    this->effects.push_back(std::move(effect));
    return *raw;
  }

  template <typename T> T *get() {
    for (const std::unique_ptr<CameraEffect> &effect : this->effects) {
      if (auto *typed = dynamic_cast<T *>(effect.get()))
        return typed;
    }

    return nullptr;
  }

  template <typename T> const T *get() const {
    for (const std::unique_ptr<CameraEffect> &effect : this->effects) {
      if (const auto *typed = dynamic_cast<const T *>(effect.get()))
        return typed;
    }

    return nullptr;
  }

  void update(const core::FrameInfo &frame);

  void apply(View2D &view, ViewZoom &zoom) const;

  void clear() { this->effects.clear(); }

  bool empty() const { return this->effects.empty(); }
};

} // namespace celeste::render

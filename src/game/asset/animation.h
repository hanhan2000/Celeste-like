#pragma once

#include "engine/animation/animation.h"

#include <memory>
#include <vector>

namespace celeste::game {

/**
 * Celeste 动画资源：基于 Celeste 图集帧数据的 2D 动画资源
 */
class Animation : public animation::Animation {
private:
  std::shared_ptr<render::Texture> texture;

public:
  bool create(std::shared_ptr<render::Texture> texture, bool loop,
              std::vector<std::unique_ptr<animation::Frame>> frames);
};

} // namespace celeste::game

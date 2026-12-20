/**
 * Player 特殊动画帧，继承 Animation 进行特殊处理
 */

#pragma once

#include "engine/animation/animation.h"
#include "engine/asset/texture.h"

#include <memory>
#include <vector>

namespace celeste::game {

/**
 * 继承 Frame，用于实现 Player 特定动画帧(如头发)
 */
class PlayerFrame : public animation::Frame {
private:
  int index = 0;

  float hairOffsetX = 0.0f;
  float hairOffsetY = 0.0f;

  int hairFrame = 0;

public:
  ~PlayerFrame() override = default;

  PlayerFrame(int index, float in, float out, asset::Subtexture subtexture,
              float hairOffsetX, float hairOffsetY, int hairFrame)
      : animation::Frame(in, out, subtexture), index(index), hairOffsetX(hairOffsetX),
        hairOffsetY(hairOffsetY), hairFrame(hairFrame) {}

  int getIndex() const { return this->index; }

  float getHairOffsetX() const { return this->hairOffsetX; }

  float getHairOffsetY() const { return this->hairOffsetY; }

  int getHairFrame() const { return this->hairFrame; }
};

class PlayerAnimation : public animation::Animation {
private:
  std::shared_ptr<asset::Texture> texture;

public:
  bool create(std::shared_ptr<asset::Texture> texture, bool loop,
              std::vector<std::unique_ptr<animation::Frame>> frames);
};

} // namespace celeste::game

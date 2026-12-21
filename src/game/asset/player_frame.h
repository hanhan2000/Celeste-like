#pragma once

#include "engine/animation/animation.h"

namespace celeste::game {

/**
 * Player 专用动画帧，携带头发偏移与头发帧
 */
class PlayerFrame : public animation::Frame {
private:
  int index = 0;

  float hairOffsetX = 0.0f;
  float hairOffsetY = 0.0f;

  int hairFrame = 0;

public:
  ~PlayerFrame() override = default;

  PlayerFrame(int index, float in, float out, render::Subtexture subtexture,
              float hairOffsetX, float hairOffsetY, int hairFrame)
      : animation::Frame(in, out, subtexture), index(index),
        hairOffsetX(hairOffsetX), hairOffsetY(hairOffsetY),
        hairFrame(hairFrame) {}

  int getIndex() const { return this->index; }

  float getHairOffsetX() const { return this->hairOffsetX; }

  float getHairOffsetY() const { return this->hairOffsetY; }

  int getHairFrame() const { return this->hairFrame; }
};

} // namespace celeste::game

/**
 * Player 特殊动画帧，继承 Animation 进行特殊处理
 */

#pragma once

#include "engine/asset/animation.h"
#include "engine/asset/asset.h"
#include "engine/asset/texture.h"
#include <memory>
#include <vector>

/**
 * 继承 Frame，用于实现 Player 特定动画帧(如头发)
 */
class PlayerFrame : public Frame {
private:
  float hairOffsetX = 0.0f;
  float hairOffsetY = 0.0f;

  int hairFrame = 0;

public:
  ~PlayerFrame() override = default;

  PlayerFrame(float in, float out, Subtexture subtexture, float hairOffsetX,
              float hairOffsetY, int hairFrame)
      : Frame(in, out, subtexture), hairOffsetX(hairOffsetX),
        hairOffsetY(hairOffsetY), hairFrame(hairFrame) {}

  float getHairOffsetX() const { return this->hairOffsetX; }

  float getHairOffsetY() const { return this->hairOffsetY; }

  int getHairFrame() const { return this->hairFrame; }
};

class PlayerAnimation : public Animation {
private:
  Texture *texture;

  int currentFrame = 0;
  float elapsed = 0.0f;

  std::vector<std::unique_ptr<PlayerFrame>> frames;

public:
  void play(float dt) override;

  bool load(AssetManager &assetManager, const std::string &path) override;

  const Frame *getCurrentFrame() const override;

  const Frame *getNextFrame() const override;

  void clear() override;
};

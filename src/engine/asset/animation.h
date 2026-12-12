#pragma once

#include "texture.h"

#include <string>
#include <vector>

class Frame {
private:
  float in = 0.0f;
  float out = 0.0f;

  Subtexture subtexture;

public:
  Frame(float in, float out, Subtexture subtexture)
      : in(in), out(out), subtexture(subtexture) {}

  Subtexture getSubtexture() const { return this->subtexture; }

  float getIn() const { return this->in; }

  float getOut() const { return this->out; }
};

// 暂时改为全虚函数，交给 game 实现
// 创建相关讨论
class Animation : public Asset {
protected:
  std::vector<Frame> frames;

public:
  static constexpr const char *TYPE_NAME = "animation";

  virtual void play() = 0;

  virtual const Frame *getCurrentFrame() const = 0;

  virtual const Frame *getNextFrame() const = 0;

  /** 清除当前动画进度 */
  virtual void clear() = 0;
};

class SimpleAnimation : public Animation {
private:
  Texture *texture = nullptr;

  bool loop = false;
  int currentFrame = 0;
  float elapsed = 0.0f;
  float last = 0.0f;

public:
  SimpleAnimation() = default;
  ~SimpleAnimation() = default;

  void play() override;

  bool load(AssetManager &assetManager, const std::string &path) override;

  const Frame *getCurrentFrame() const override;

  const Frame *getNextFrame() const override;

  void clear() override;
};

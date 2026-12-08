#pragma once

#include "texture.h"

#include <string>
#include <vector>

class Frame {
private:
  float in = 0.0f;
  float out = 0.0f;

  Texture *texture = nullptr;

public:
  Frame(float in, float out, Texture *texture)
      : in(in), out(out), texture(texture) {}
  ~Frame();

  Texture *getTexture() const { return this->texture; }

  float getIn() const { return this->in; }

  float getOut() const { return this->out; }
};

class Animation : public Asset {
private:
  std::vector<Frame *> frames;

  std::string element;

  std::string id;

  bool loop = false;
  int currentFrame = 0;
  float elapsed = 0.0f;
  float last = 0.0f;

public:
  static constexpr const char *TYPE_NAME = "animation";

  Animation();
  ~Animation();

  bool load(const std::string &path) override;

  void play();

  Frame *getCurrentFrame();

  Frame *getNextFrame();

  /** 清除当前动画进度 */
  void clear();
};

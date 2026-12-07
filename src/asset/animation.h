#pragma once

#include "texture.h"

#include <string>
#include <vector>

class Frame {
private:
  float time;

  Texture *texture = nullptr;

public:
  Frame(float time, Texture *texture) : time(time), texture(texture) {}
  ~Frame();

  Texture *getTexture() const { return this->texture; }

  float getTime() const { return this->time; }
};

class Animation : public Asset {
private:
  std::vector<Frame *> frames;

  std::string element;

  std::string id;

  bool loop = false;
  int currentFrame = 0;
  float elasped = 0.0f;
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

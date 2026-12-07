#pragma once

#include "texture.h"

#include <string>
#include <vector>

class Frame {
private:
  Texture *texture = nullptr;

public:
  Frame(Texture *texture) : texture(texture) {}
  ~Frame();

  Texture *getTexture() const { return this->texture; }
};

class Animation : public Asset {
private:
  std::vector<Frame *> frames;

  int currentFrame = 0;

  std::string element;

  std::string id;

public:
  static constexpr const char *TYPE_NAME = "animation";

  Animation();
  ~Animation();

  bool load(const std::string &path) override;

  void play();

  Frame *getCurrentFrame();

  /** 清除当前动画进度 */
  void clear();
};

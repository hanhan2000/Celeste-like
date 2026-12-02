#include "asset.h"
#include <string>
#include <vector>

class Texture : public Asset {
private:
  unsigned char *pixels = nullptr;

  int width = 0;
  int height = 0;

public:
  ~Texture();

  bool load(std::string path) override;
};

class Frame {
private:
  Texture *texture = nullptr;

public:
  Frame(Texture *texture) : texture(texture) {}
  ~Frame();
};

class Animation : public Asset {
private:
  std::vector<Frame *> frames;

  int currentFrame = 0;

public:
  Animation();
  ~Animation();

  bool load(std::string path) override;

  void play();

  Frame *getCurrentFrame();

  /** 清除当前动画进度 */
  void clear();
};

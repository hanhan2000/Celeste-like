#include "../render/texture.h"

#include <memory>
#include <string>
#include <vector>

class Frame {
private:
  // 建议修复，将使用资产管理器接替资源管理
  std::shared_ptr<Texture> texture;

public:
  explicit Frame(std::shared_ptr<Texture> texture)
      : texture(std::move(texture)) {}
  ~Frame() {}

  Texture *getTexture() { return this->texture.get(); }

  void destroy();
};

class Animation {
private:
  std::string element;

  std::string id;

  std::vector<Frame> frames;

  int currentFrame = 0;

public:
  /**
   * 构建 Animation 对象
   *
   * @param animPath anim动画描述文件
   */
  Animation(const std::string &animFolder);
  // 手动创建动画帧
  // 考虑是否存在这种场景
  // Animation(std::vector<Frame> frames) = default;
  ~Animation() { this->destroy(); }

  // 正常播放动画
  // 当前帧过期则会更新下一帧
  void play();

  /** 获取当前帧 */
  Frame *getCurrentFrame() {
    if (this->frames.empty())
      return nullptr;

    return &this->frames[this->currentFrame];
  }

  /** 清空当前动画进度 */
  void clear();

  void destroy();
};

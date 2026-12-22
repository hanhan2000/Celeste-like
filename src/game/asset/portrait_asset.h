#pragma once

#include "engine/asset/asset.h"
#include "engine/render/texture.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace celeste::game {

struct PortraitFrame {
  float x = 0.0f;
  float y = 0.0f;
  float width = 0.0f;
  float height = 0.0f;
};

struct PortraitLink {
  std::string animation;
  float weight = 1.0f;
};

struct PortraitAnimation {
  float delay = 0.1f;
  std::vector<PortraitFrame> frames;
  std::vector<PortraitLink> next;
};

struct PortraitSpriteData {
  std::shared_ptr<render::Texture> texture;
  float frameSize = 160.0f;
  std::string textbox = "default";
  std::unordered_map<std::string, PortraitAnimation> animations;

  const PortraitAnimation *getAnimation(const std::string &id) const {
    const auto it = this->animations.find(id);
    if (it == this->animations.end())
      return nullptr;

    return &it->second;
  }
};

class PortraitAsset : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "portrait";

  void set(std::unordered_map<std::string, PortraitSpriteData> sprites) {
    this->sprites = std::move(sprites);
  }

  const PortraitSpriteData *getSprite(const std::string &id) const {
    const auto it = this->sprites.find(id);
    if (it == this->sprites.end())
      return nullptr;

    return &it->second;
  }

private:
  std::unordered_map<std::string, PortraitSpriteData> sprites;
};

} // namespace celeste::game

#pragma once

#include "engine/asset/asset.h"
#include "engine/asset/texture.h"
#include "engine/service/service.h"

#include <string>
#include <string_view>
#include <unordered_map>

class TextureAtlas : public Service {
private:
  std::string indexPath;

  std::unordered_map<std::string, Subtexture> frames;

public:
  explicit TextureAtlas(std::string indexPath);

  bool initialize(ServiceHost &host) override;

  void shutdown() override;

  static std::string normalize(std::string_view name);

  bool load(AssetManager &assetManager, const std::string &indexPath);

  const Subtexture *get(std::string_view name) const;
};

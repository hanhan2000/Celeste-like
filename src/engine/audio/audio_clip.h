#pragma once

#include "engine/asset/asset.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class AudioClip : public Asset {
private:
  std::string sourcePath;
  std::vector<std::uint8_t> data;

public:
  static constexpr const char *TYPE_NAME = "audio_clip";

  bool load(AssetManager &assetManager, const std::string &path) override;

  const std::string &getSourcePath() const { return this->sourcePath; }

  const std::uint8_t *getData() const { return this->data.data(); }

  std::size_t getSize() const { return this->data.size(); }
};

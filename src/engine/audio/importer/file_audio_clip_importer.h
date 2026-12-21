#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/audio/audio_clip.h"

#include <string>
#include <vector>

namespace celeste::audio {

class FileAudioClipImporter final
    : public asset::TypedAssetImporter<AudioClip> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              AudioClip &clip) const override;
};

} // namespace celeste::audio

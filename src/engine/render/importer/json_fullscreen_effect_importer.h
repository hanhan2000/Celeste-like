#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/render/fullscreen_effect.h"

#include <string>
#include <vector>

namespace celeste::render {

class JsonFullscreenEffectImporter final
    : public asset::TypedAssetImporter<FullscreenEffect> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              FullscreenEffect &effect) const override;
};

}

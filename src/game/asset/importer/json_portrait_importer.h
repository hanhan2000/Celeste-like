#pragma once

#include "engine/asset/asset_importer.h"
#include "game/asset/portrait_asset.h"

#include <string>
#include <vector>

namespace celeste::game {

class JsonPortraitImporter final
    : public asset::TypedAssetImporter<PortraitAsset> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              PortraitAsset &portrait) const override;
};

} // namespace celeste::game

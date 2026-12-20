#pragma once

#include "engine/asset/asset_importer.h"
#include "game/asset/map_asset.h"

#include <string>
#include <vector>

namespace celeste::game {

class BinaryMapImporter final : public asset::TypedAssetImporter<MapAsset> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              MapAsset &mapAsset) const override;
};

} // namespace celeste::game

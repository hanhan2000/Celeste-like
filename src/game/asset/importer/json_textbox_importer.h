#pragma once

#include "engine/asset/asset_importer.h"
#include "game/asset/textbox_asset.h"

#include <string>
#include <vector>

namespace celeste::game {

class JsonTextboxImporter final
    : public asset::TypedAssetImporter<TextboxAsset> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              TextboxAsset &textbox) const override;
};

} // namespace celeste::game

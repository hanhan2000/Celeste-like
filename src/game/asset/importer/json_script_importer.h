#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/script/script_asset.h"

#include <string>
#include <vector>

namespace celeste::game {

class JsonScriptImporter final
    : public asset::TypedAssetImporter<script::ScriptAsset> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              script::ScriptAsset &scriptAsset) const override;
};

} // namespace celeste::game

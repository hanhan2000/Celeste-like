#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/script/script_asset.h"

#include <string>
#include <vector>

namespace celeste::script {

class JsonScriptImporter final
    : public asset::TypedAssetImporter<ScriptAsset> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              ScriptAsset &script) const override;
};

} // namespace celeste::script

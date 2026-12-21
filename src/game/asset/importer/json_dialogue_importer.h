#pragma once

#include "engine/asset/asset_importer.h"
#include "game/asset/dialogue_asset.h"

#include <string>
#include <vector>

namespace celeste::game {

class JsonDialogueImporter final
    : public asset::TypedAssetImporter<DialogueAsset> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              DialogueAsset &dialogue) const override;
};

} // namespace celeste::game

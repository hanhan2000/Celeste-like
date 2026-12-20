#pragma once

#include "engine/asset/asset_importer.h"
#include "game/asset/animation.h"

#include <string>
#include <vector>

namespace celeste::game {

class JsonAnimationImporter final
    : public asset::TypedAssetImporter<Animation> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              Animation &animationAsset) const override;
};

} // namespace celeste::game

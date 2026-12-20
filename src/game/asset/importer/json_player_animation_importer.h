#pragma once

#include "engine/asset/asset_importer.h"
#include "game/asset/player_animation.h"

#include <string>
#include <vector>

namespace celeste::game {

class JsonPlayerAnimationImporter final
    : public asset::TypedAssetImporter<PlayerAnimation> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              PlayerAnimation &animationAsset) const override;
};

} // namespace celeste::game

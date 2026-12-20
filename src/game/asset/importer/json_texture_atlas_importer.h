#pragma once

#include "engine/asset/asset_importer.h"
#include "game/asset/texture_atlas.h"

#include <string>
#include <vector>

namespace celeste::game {

class JsonTextureAtlasImporter final
    : public asset::TypedAssetImporter<TextureAtlas> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              TextureAtlas &atlas) const override;
};

} // namespace celeste::game

#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/asset/texture.h"

#include <string>
#include <vector>

namespace celeste::asset {

class PngTextureImporter final : public TypedAssetImporter<Texture> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(AssetManager &assetManager, const std::string &path,
              Texture &texture) const override;
};

} // namespace celeste::asset

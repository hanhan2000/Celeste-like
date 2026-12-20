#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/asset/bitmap_font.h"

#include <string>
#include <vector>

namespace celeste::asset {

class JsonBitmapFontImporter final : public TypedAssetImporter<BitmapFont> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(AssetManager &assetManager, const std::string &path,
              BitmapFont &font) const override;
};

} // namespace celeste::asset

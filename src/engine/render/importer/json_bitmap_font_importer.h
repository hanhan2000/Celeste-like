#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/render/bitmap_font.h"

#include <string>
#include <vector>

namespace celeste::render {

class JsonBitmapFontImporter final
    : public asset::TypedAssetImporter<BitmapFont> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              BitmapFont &font) const override;
};

} // namespace celeste::render

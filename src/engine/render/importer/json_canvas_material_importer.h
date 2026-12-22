#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/render/canvas_material.h"

#include <string>
#include <vector>

namespace celeste::render {

class JsonCanvasMaterialImporter final
    : public asset::TypedAssetImporter<CanvasMaterial> {
public:
  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              CanvasMaterial &material) const override;
};

}

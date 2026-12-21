#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/render/material.h"

#include <string>
#include <vector>

namespace celeste::render {

class JsonMaterialImporter final : public asset::TypedAssetImporter<Material> {
private:
  RenderResourceApi &resources;

public:
  explicit JsonMaterialImporter(RenderResourceApi &resources)
      : resources(resources) {}

  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              Material &material) const override;
};

} // namespace celeste::render

#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/render/mesh.h"

#include <string>
#include <vector>

namespace celeste::render {

class ObjMeshImporter final : public asset::TypedAssetImporter<Mesh> {
private:
  RenderResourceApi &resources;

public:
  explicit ObjMeshImporter(RenderResourceApi &resources)
      : resources(resources) {}

  std::vector<std::string> getExtensions() const override;

protected:
  bool import(asset::AssetManager &assetManager, const std::string &path,
              Mesh &mesh) const override;
};

} // namespace celeste::render

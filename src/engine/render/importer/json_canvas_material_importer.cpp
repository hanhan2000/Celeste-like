#include "engine/render/importer/json_canvas_material_importer.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <vector>

namespace celeste::render {

std::vector<std::string>
JsonCanvasMaterialImporter::getExtensions() const {
  return {"json"};
}

bool JsonCanvasMaterialImporter::import(asset::AssetManager &assetManager,
                                        const std::string &path,
                                        CanvasMaterial &material) const {
  std::ifstream file(path);
  if (!file.is_open())
    return false;

  nlohmann::json root;
  try {
    file >> root;

    CanvasMaterialDesc desc;
    if (root.contains("vertex"))
      desc.vertexPath = root.at("vertex").get<std::string>();
    desc.fragmentPath = root.at("fragment").get<std::string>();
    return material.create(assetManager, desc);
  } catch (const nlohmann::json::exception &) {
    return false;
  }
}

}

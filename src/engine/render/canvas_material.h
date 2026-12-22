#pragma once

#include "engine/asset/asset.h"

#include <string>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::render {

struct CanvasMaterialDesc {
  std::string vertexPath;
  std::string fragmentPath;
};

class CanvasMaterial : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "canvas_material";

private:
  std::string vertexPath;
  std::string fragmentPath;

public:
  bool create(asset::AssetManager &assetManager, const CanvasMaterialDesc &desc);

  const std::string &getVertexPath() const { return this->vertexPath; }
  const std::string &getFragmentPath() const { return this->fragmentPath; }
};

}

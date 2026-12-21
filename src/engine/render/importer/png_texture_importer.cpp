#include "engine/render/importer/png_texture_importer.h"

#include "engine/asset/asset.h"

#include <cstdio>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace celeste::render {

std::vector<std::string> PngTextureImporter::getExtensions() const {
  return {"png"};
}

bool PngTextureImporter::import(asset::AssetManager &,
                                const std::string &path,
                                Texture &texture) const {
  if (path.empty())
    return false;

  int width = 0;
  int height = 0;
  int channels = 0;
  unsigned char *pixels =
      stbi_load(path.c_str(), &width, &height, &channels, 4);
  if (pixels == nullptr) {
    std::fprintf(stderr, "无法加载纹理: %s (%s)", path.c_str(),
                 stbi_failure_reason());
    return false;
  }

  const bool created = texture.create(this->resources, width, height, pixels);
  stbi_image_free(pixels);
  return created;
}

} // namespace celeste::render

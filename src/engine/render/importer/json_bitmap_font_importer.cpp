#include "engine/render/importer/json_bitmap_font_importer.h"

#include <fstream>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <utility>

namespace celeste::render {

std::vector<std::string> JsonBitmapFontImporter::getExtensions() const {
  return {"json"};
}

bool JsonBitmapFontImporter::import(asset::AssetManager &assetManager,
                                    const std::string &path,
                                    BitmapFont &font) const {
  std::ifstream file(path);
  if (!file.is_open())
    return false;

  nlohmann::json root;
  try {
    file >> root;
  } catch (const nlohmann::json::exception &) {
    return false;
  }

  try {
    const std::string page = root.at("pages").at(0).get<std::string>();
    std::shared_ptr<Texture> texture = assetManager.acquire<Texture>(page);
    if (texture == nullptr)
      return false;

    const float lineHeight = root.at("lineHeight").get<float>();
    std::unordered_map<uint32_t, BitmapFont::Glyph> glyphs;

    for (const auto &item : root.at("chars")) {
      const float x = item.at("x").get<float>();
      const float y = item.at("y").get<float>();
      const float width = item.at("width").get<float>();
      const float height = item.at("height").get<float>();

      Subtexture subtexture(texture.get(), width, height, width, height, x, y);
      subtexture.setOffsetX(item.at("xoffset").get<float>());
      subtexture.setOffsetY(item.at("yoffset").get<float>());

      BitmapFont::Glyph glyph;
      glyph.subtexture = subtexture;
      glyph.advance = item.at("xadvance").get<float>();

      glyphs.emplace(item.at("id").get<uint32_t>(), glyph);
    }

    return font.create(std::move(texture), lineHeight, std::move(glyphs));
  } catch (const nlohmann::json::exception &) {
    return false;
  }
}

} // namespace celeste::render

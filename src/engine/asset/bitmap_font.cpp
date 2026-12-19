#include "engine/asset/bitmap_font.h"

#include <fstream>
#include <nlohmann/json.hpp>

bool BitmapFont::load(AssetManager &assetManager, const std::string &path) {
  std::ifstream file(path);
  if (!file.is_open())
    return false;

  nlohmann::json root;
  try {
    file >> root;
  } catch (const nlohmann::json::exception &) {
    return false;
  }

  this->glyphs.clear();

  try {
    const std::string page = root.at("pages").at(0).get<std::string>();
    this->texture = assetManager.acquire<Texture>(page);
    if (this->texture == nullptr)
      return false;

    this->lineHeight = root.at("lineHeight").get<float>();

    for (const auto &item : root.at("chars")) {
      const float x = item.at("x").get<float>();
      const float y = item.at("y").get<float>();
      const float width = item.at("width").get<float>();
      const float height = item.at("height").get<float>();

      Subtexture subtexture(this->texture.get(), width, height, width, height,
                            x, y);
      subtexture.setOffsetX(item.at("xoffset").get<float>());
      subtexture.setOffsetY(item.at("yoffset").get<float>());

      Glyph glyph;
      glyph.subtexture = subtexture;
      glyph.advance = item.at("xadvance").get<float>();

      this->glyphs.emplace(item.at("id").get<uint32_t>(), glyph);
    }
  } catch (const nlohmann::json::exception &) {
    return false;
  }

  return true;
}

const BitmapFont::Glyph *BitmapFont::getGlyph(uint32_t codepoint) const {
  const auto it = this->glyphs.find(codepoint);
  if (it == this->glyphs.end())
    return nullptr;

  return &it->second;
}

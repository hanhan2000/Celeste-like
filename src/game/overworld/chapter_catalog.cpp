#include "game/overworld/chapter_catalog.h"

#include "engine/asset/asset.h"
#include "engine/render/color.h"

#include <cstdio>
#include <fstream>
#include <nlohmann/json.hpp>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;

namespace {

bool readVec3(const nlohmann::json &value, Vec3 &result) {
  if (!value.is_array() || value.size() != 3)
    return false;
  for (const auto &component : value) {
    if (!component.is_number())
      return false;
  }

  result.x = value[0].get<float>();
  result.y = value[1].get<float>();
  result.z = value[2].get<float>();
  return true;
}

bool readPose(const nlohmann::json &value, MountainPose &result) {
  if (!value.contains("position") || !value.contains("target"))
    return false;
  return readVec3(value["position"], result.position) &&
         readVec3(value["target"], result.target);
}

bool readColor(const nlohmann::json &value, Color &result) {
  if (!value.is_string())
    return false;

  const std::string text = value.get<std::string>();
  if (text.size() != 6)
    return false;

  try {
    std::size_t parsed = 0;
    const unsigned long hex = std::stoul(text, &parsed, 16);
    if (parsed != text.size())
      return false;

    result = Color::fromHex(static_cast<std::uint32_t>(hex));
    return true;
  } catch (const std::exception &) {
    return false;
  }
}

} // namespace

bool ChapterCatalog::load(AssetManager &assets) {
  std::ifstream file(assets.getPath("overworld/chapters.json"));
  if (!file.is_open())
    return false;

  nlohmann::json root;
  try {
    file >> root;
  } catch (const nlohmann::json::exception &) {
    return false;
  }

  if (!root.contains("chapters") || !root["chapters"].is_array())
    return false;

  std::vector<ChapterData> loaded;
  for (const auto &entry : root["chapters"]) {
    if (!entry.is_object() || !entry.contains("id") ||
        !entry["id"].is_number_integer())
      continue;

    ChapterData chapter;
    chapter.id = entry["id"].get<int>();
    chapter.name = entry.value("name", std::string());
    chapter.mapKey = entry.value("map", std::string());
    chapter.startLevel = entry.value("startLevel", std::string());
    chapter.icon = entry.value("icon", std::string());
    chapter.iconBack = entry.value("iconBack", std::string());
    chapter.interlude = entry.value("interlude", false);
    chapter.mountainState = entry.value("mountainState", 0);

    if (chapter.name.empty() || chapter.mapKey.empty() ||
        chapter.icon.empty())
      continue;

    if (!entry.contains("titleBaseColor") ||
        !readColor(entry["titleBaseColor"], chapter.titleBaseColor) ||
        !entry.contains("titleAccentColor") ||
        !readColor(entry["titleAccentColor"], chapter.titleAccentColor) ||
        !entry.contains("titleTextColor") ||
        !readColor(entry["titleTextColor"], chapter.titleTextColor))
      continue;

    if (!entry.contains("idle") || !readPose(entry["idle"], chapter.idle) ||
        !entry.contains("select") || !readPose(entry["select"], chapter.select) ||
        !entry.contains("zoom") || !readPose(entry["zoom"], chapter.zoom))
      continue;

    if (entry.contains("cursor") && !readVec3(entry["cursor"], chapter.cursor))
      continue;

    loaded.push_back(std::move(chapter));
  }

  if (loaded.empty()) {
    std::fprintf(stderr, "Overworld 章节数据加载失败，文件为空或字段不完整\n");
    return false;
  }

  this->chapters = std::move(loaded);
  return true;
}

const ChapterData *ChapterCatalog::findById(int id) const {
  for (const ChapterData &chapter : this->chapters) {
    if (chapter.id == id)
      return &chapter;
  }
  return nullptr;
}

const ChapterData *ChapterCatalog::findByMapKey(
    const std::string &mapKey) const {
  for (const ChapterData &chapter : this->chapters) {
    if (chapter.mapKey == mapKey)
      return &chapter;
  }
  return nullptr;
}

int ChapterCatalog::indexOfMapKey(const std::string &mapKey) const {
  for (std::size_t i = 0; i < this->chapters.size(); i++) {
    if (this->chapters[i].mapKey == mapKey)
      return static_cast<int>(i);
  }
  return -1;
}

} // namespace celeste::game

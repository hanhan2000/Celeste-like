#pragma once

#include "engine/math/vec.h"
#include "engine/render/color.h"
#include "game/map/mountain_pose.h"

#include <string>
#include <vector>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::game {

// 原版 AreaData 中 Overworld 需要的字段，数据来自官方 AreaData 与 AreaViews。
struct ChapterData {
  int id = 0;
  std::string name;
  std::string mapKey;
  std::string startLevel;
  std::string icon;
  std::string iconBack;
  bool interlude = false;
  render::Color titleBaseColor;
  render::Color titleAccentColor;
  render::Color titleTextColor;
  int mountainState = 0;
  MountainPose idle;
  MountainPose select;
  MountainPose zoom;
  math::Vec3 cursor;
};

class ChapterCatalog {
private:
  std::vector<ChapterData> chapters;

public:
  bool load(asset::AssetManager &assets);

  const std::vector<ChapterData> &getChapters() const {
    return this->chapters;
  }

  const ChapterData *findById(int id) const;

  const ChapterData *findByMapKey(const std::string &mapKey) const;

  int indexOfMapKey(const std::string &mapKey) const;
};

} // namespace celeste::game

#pragma once

#include <map>
#include <set>
#include <string>

namespace celeste::game {

inline constexpr int SAVE_SCHEMA_VERSION = 1;
inline constexpr const char *DEFAULT_MAP_ID = "0-Intro";

struct MapProgress {
  bool completed = false;
  int deaths = 0;
  double playTimeSeconds = 0.0;
};

struct SaveData {
  std::string playerName = "Madeline";
  std::string currentMap = DEFAULT_MAP_ID;
  std::string currentLevel;
  std::set<std::string> unlockedMaps{DEFAULT_MAP_ID};
  std::map<std::string, MapProgress> maps{{DEFAULT_MAP_ID, {}}};
};

} // namespace celeste::game

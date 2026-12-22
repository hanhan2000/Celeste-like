#pragma once

#include <map>
#include <optional>
#include <set>
#include <string>

namespace celeste::game {

inline constexpr int SAVE_SCHEMA_VERSION = 4;
inline constexpr int SAVE_SLOT_COUNT = 3;
inline constexpr const char *DEFAULT_MAP_ID = "0-Intro";
inline constexpr const char *DEFAULT_PLAYER_NAME = "Madeline";

struct NewSaveSettings {
  std::string playerName = DEFAULT_PLAYER_NAME;
  bool assistMode = false;
  bool variantMode = false;
};

struct MapStats {
  bool completed = false;
  int deaths = 0;
  double playTimeSeconds = 0.0;
  std::set<std::string> checkpoints;
  std::set<std::string> strawberries;
  bool cassette = false;
  bool goldenBerry = false;
  bool crystalHeart = false;
};

struct SaveSession {
  std::string mapKey = DEFAULT_MAP_ID;
  std::string level;
  bool inArea = true;
  std::set<std::string> flags;
};

struct SaveData {
  std::string playerName = DEFAULT_PLAYER_NAME;
  bool assistMode = false;
  bool variantMode = false;
  std::string lastArea = DEFAULT_MAP_ID;
  std::set<std::string> unlockedMaps{DEFAULT_MAP_ID};
  std::map<std::string, MapStats> maps{{DEFAULT_MAP_ID, {}}};
  std::optional<SaveSession> currentSession;
};

inline bool isValidSaveSlot(int slot) {
  return slot >= 0 && slot < SAVE_SLOT_COUNT;
}

inline int getTotalDeaths(const SaveData &save) {
  int total = 0;
  for (const auto &entry : save.maps)
    total += entry.second.deaths;
  return total;
}

inline double getTotalPlayTimeSeconds(const SaveData &save) {
  double total = 0.0;
  for (const auto &entry : save.maps)
    total += entry.second.playTimeSeconds;
  return total;
}

} // namespace celeste::game

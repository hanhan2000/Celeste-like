#pragma once

#include "game/save/save_data.h"

#include <optional>
#include <set>
#include <string>

namespace celeste::game {

struct SaveAreaProgress {
  bool completed = false;
  int deaths = 0;
  double playTimeSeconds = 0.0;
  int strawberries = 0;
  bool cassette = false;
  bool goldenBerry = false;
  bool crystalHeart = false;
};

struct SaveSessionSnapshot {
  std::string areaKey;
  std::string levelName;
  bool inArea = false;
};

enum class CheckpointResult {
  Recorded,
  AlreadyRecorded,
  NotInArea,
};

class SaveProgress {
private:
  friend class Save;

  std::string lastArea = DEFAULT_MAP_ID;
  std::set<std::string> unlockedMaps{DEFAULT_MAP_ID};
  std::map<std::string, MapStats> maps{{DEFAULT_MAP_ID, {}}};
  std::optional<SaveSession> currentSession;

  SaveProgress(std::string lastArea, std::set<std::string> unlockedMaps,
               std::map<std::string, MapStats> maps,
               std::optional<SaveSession> currentSession);
  const std::string &getCurrentMapKey() const;

public:
  SaveProgress() = default;

  std::string getLastAreaKey() const;
  std::string getCurrentAreaKey() const;
  std::optional<SaveSessionSnapshot> getCurrentSession() const;
  bool canResumeArea() const;
  bool isAreaUnlocked(const std::string &areaKey) const;
  SaveAreaProgress getAreaProgress(const std::string &areaKey) const;
  bool hasFlag(const std::string &flag) const;
  std::set<std::string> getSessionFlags() const;

  void recordPlayTime(double seconds);
  void recordDeath();
  void setCurrentLevel(const std::string &levelName);
  CheckpointResult recordCheckpoint(const std::string &levelName);
  void setFlag(const std::string &flag);

  bool hasStrawberry(const std::string &levelName, int entityId) const;
  bool recordStrawberry(const std::string &levelName, int entityId);
  bool hasCassette() const;
  bool recordCassette();
  bool hasGoldenBerry() const;
  bool recordGoldenBerry();
  bool hasCrystalHeart() const;
  bool recordCrystalHeart();
  int getTotalCrystalHearts() const;

  bool enterArea(const std::string &areaKey);
  bool unlockArea(const std::string &areaKey);
  void leaveArea();
  void discardSession();
  void completeArea();
};

} // namespace celeste::game

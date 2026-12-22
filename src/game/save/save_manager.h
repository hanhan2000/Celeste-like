#pragma once

#include "engine/service/service.h"
#include "game/save/save_data.h"
#include "game/save/save_store.h"

#include <filesystem>
#include <optional>
#include <set>
#include <string>

namespace celeste::game {

enum class SaveSlotState {
  Empty,
  Ready,
  Corrupted,
  UnsupportedVersion,
  IoError,
};

struct SaveSlotInfo {
  SaveSlotState state = SaveSlotState::Empty;
  bool usedBackup = false;

  std::string playerName;
  std::string areaKey;
  int totalDeaths = 0;
  double totalPlayTimeSeconds = 0.0;
  bool assistMode = false;
  bool variantMode = false;
};

struct SaveAreaStats {
  bool completed = false;
  int deaths = 0;
  double playTimeSeconds = 0.0;
};

struct SaveSessionInfo {
  std::string mapKey;
  std::string level;
  bool inArea = false;
};

class SaveManager : public service::Service {
private:
  SaveStore store;
  SaveData data;
  int activeSlot = -1;

  const std::string &getActiveMapKey() const;

public:
  explicit SaveManager(std::filesystem::path directory);

  SaveSlotInfo inspect(int slot) const;
  SaveSlotInfo load(int slot);
  void startNew(int slot, const NewSaveSettings &settings = {});
  bool save();
  bool deleteSlot(int slot);

  bool isActive() const { return this->activeSlot >= 0; }
  int getActiveSlot() const { return this->activeSlot; }

  std::string getPlayerName() const;
  std::string getLastArea() const;
  std::string getActiveAreaKey() const;
  std::optional<SaveSessionInfo> getSession() const;
  bool hasResumableSession() const;
  bool isAreaUnlocked(const std::string &mapKey) const;
  SaveAreaStats getAreaStats(const std::string &mapKey) const;
  bool getFlag(const std::string &flag) const;
  std::set<std::string> getFlags() const;

  void applySettings(bool assistMode, bool variantMode);
  void addPlayTime(double seconds);

  void addDeath();

  void updateCurrentLevel(const std::string &level);

  bool reachCheckpoint(const std::string &level);

  void setFlag(const std::string &flag);

  void beginAreaSession();

  bool startAreaSession(const std::string &mapKey);

  void leaveArea();

  void clearSession();

  void completeCurrentArea();
};

} // namespace celeste::game

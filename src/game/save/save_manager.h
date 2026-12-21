#pragma once

#include "engine/service/service.h"
#include "game/save/save_data.h"
#include "game/save/save_store.h"

#include <filesystem>
#include <string>

namespace celeste::game {

class SaveManager : public service::Service {
private:
  SaveStore store;
  SaveData data;
  int activeSlot = -1;

  const std::string &getActiveMapKey() const;

public:
  explicit SaveManager(std::filesystem::path directory);

  SaveLoadResult inspect(int slot) const;
  SaveLoadResult load(int slot);
  void startNew(int slot, const NewSaveSettings &settings = {});
  bool save();
  bool deleteSlot(int slot);

  void addPlayTime(double seconds);

  void addDeath();

  void updateCurrentLevel(const std::string &level);

  bool reachCheckpoint(const std::string &level);

  bool getFlag(const std::string &flag) const;

  void setFlag(const std::string &flag);

  void beginAreaSession();

  bool startAreaSession(const std::string &mapKey);

  void completeCurrentArea();

  bool isAreaCompleted() const;

  bool isActive() const { return this->activeSlot >= 0; }

  int getActiveSlot() const { return this->activeSlot; }

  SaveData &getData() { return this->data; }

  const SaveData &getData() const { return this->data; }
};

} // namespace celeste::game

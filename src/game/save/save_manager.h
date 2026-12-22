#pragma once

#include "engine/service/service.h"
#include "game/save/save_data.h"
#include "game/save/save_store.h"

#include <filesystem>
#include <memory>
#include <string>

namespace celeste::game {

class Save;

enum class SaveSlotState {
  Empty,
  Valid,
  Corrupted,
  UnsupportedVersion,
  IoError,
};

struct SaveSlotSummary {
  SaveSlotState state = SaveSlotState::Empty;
  bool usedBackup = false;

  std::string playerName;
  std::string areaKey;
  int totalDeaths = 0;
  double totalPlayTimeSeconds = 0.0;
  bool assistMode = false;
  bool variantMode = false;
};

class SaveManager : public service::Service {
private:
  SaveStore store;
  std::unique_ptr<Save> activeSave;
  int activeSlot = -1;

public:
  explicit SaveManager(std::filesystem::path directory);
  ~SaveManager() override;

  SaveSlotSummary inspectSlot(int slot) const;

  SaveSlotSummary openSlot(int slot);

  Save *createSlot(int slot, const NewSaveSettings &settings = {});

  bool deleteSlot(int slot);

  bool save();

  Save *getActive();

  const Save *getActive() const;

  bool hasActiveSlot() const { return this->activeSlot >= 0; }

  int getActiveSlot() const { return this->activeSlot; }
};

} // namespace celeste::game

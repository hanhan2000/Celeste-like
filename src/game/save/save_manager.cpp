#include "game/save/save_manager.h"

#include "game/save/save.h"

#include <memory>
#include <utility>

namespace celeste::game {

namespace {

SaveSlotState toSlotState(SaveLoadStatus status) {
  switch (status) {
  case SaveLoadStatus::Loaded:
    return SaveSlotState::Valid;
  case SaveLoadStatus::NotFound:
    return SaveSlotState::Empty;
  case SaveLoadStatus::Corrupted:
    return SaveSlotState::Corrupted;
  case SaveLoadStatus::UnsupportedVersion:
    return SaveSlotState::UnsupportedVersion;
  case SaveLoadStatus::IoError:
    return SaveSlotState::IoError;
  }

  return SaveSlotState::Corrupted;
}

SaveSlotSummary makeSlotSummary(const SaveLoadResult &result) {
  SaveSlotSummary summary;
  summary.state = toSlotState(result.status);
  summary.usedBackup = result.usedBackup;

  if (result.status != SaveLoadStatus::Loaded)
    return summary;

  const SaveData &saveData = result.data;
  summary.playerName = saveData.playerName;
  summary.areaKey = saveData.currentSession ? saveData.currentSession->mapKey
                                            : saveData.lastArea;
  summary.totalDeaths = getTotalDeaths(saveData);
  summary.totalPlayTimeSeconds = getTotalPlayTimeSeconds(saveData);
  summary.assistMode = saveData.assistMode;
  summary.variantMode = saveData.variantMode;
  return summary;
}

} // namespace

SaveManager::SaveManager(std::filesystem::path directory)
    : store(std::move(directory)) {}

SaveManager::~SaveManager() = default;

SaveSlotSummary SaveManager::inspectSlot(int slot) const {
  return makeSlotSummary(this->store.load(slot));
}

SaveSlotSummary SaveManager::openSlot(int slot) {
  SaveLoadResult result = this->store.load(slot);
  SaveSlotSummary summary = makeSlotSummary(result);

  if (result.status != SaveLoadStatus::Loaded) {
    this->activeSlot = -1;
    this->activeSave.reset();
    return summary;
  }

  this->activeSave = std::unique_ptr<Save>(new Save(std::move(result.data)));
  this->activeSlot = slot;
  return summary;
}

Save *SaveManager::createSlot(int slot, const NewSaveSettings &settings) {
  if (!isValidSaveSlot(slot))
    return nullptr;

  this->activeSave = std::make_unique<Save>(settings);
  this->activeSlot = slot;
  return this->activeSave.get();
}

bool SaveManager::deleteSlot(int slot) {
  if (slot == this->activeSlot) {
    this->activeSlot = -1;
    this->activeSave.reset();
  }
  return this->store.remove(slot);
}

bool SaveManager::save() {
  if (this->activeSlot < 0 || this->activeSave == nullptr)
    return false;

  return this->store.save(this->activeSlot, this->activeSave->toData());
}

Save *SaveManager::getActive() { return this->activeSave.get(); }

const Save *SaveManager::getActive() const { return this->activeSave.get(); }

} // namespace celeste::game

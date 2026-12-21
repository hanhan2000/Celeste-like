#include "game/save/save_manager.h"

#include <utility>

namespace celeste::game {

SaveManager::SaveManager(std::filesystem::path directory)
    : store(std::move(directory)) {}

SaveLoadResult SaveManager::inspect(int slot) const {
  return this->store.load(slot);
}

SaveLoadResult SaveManager::load(int slot) {
  SaveLoadResult result = this->store.load(slot);
  if (result.status != SaveLoadStatus::Loaded) {
    this->activeSlot = -1;
    this->data = SaveData{};
    return result;
  }

  this->data = result.data;
  this->activeSlot = slot;
  return result;
}

void SaveManager::startNew(int slot, const NewSaveSettings &settings) {
  if (!isValidSaveSlot(slot))
    return;

  this->data = SaveData{};
  if (!settings.playerName.empty())
    this->data.playerName = settings.playerName;
  this->data.assistMode = settings.assistMode;
  this->data.variantMode = settings.variantMode;
  this->data.currentSession = SaveSession{};
  this->activeSlot = slot;
}

bool SaveManager::save() {
  if (this->activeSlot < 0)
    return false;
  return this->store.save(this->activeSlot, this->data);
}

bool SaveManager::deleteSlot(int slot) {
  if (slot == this->activeSlot) {
    this->activeSlot = -1;
    this->data = SaveData{};
  }
  return this->store.remove(slot);
}

void SaveManager::addPlayTime(double seconds) {
  if (this->activeSlot < 0 || seconds <= 0.0)
    return;
  if (!this->data.currentSession || !this->data.currentSession->inArea)
    return;

  this->data.maps[this->getActiveMapKey()].playTimeSeconds += seconds;
}

void SaveManager::addDeath() {
  if (this->activeSlot < 0)
    return;
  if (!this->data.currentSession || !this->data.currentSession->inArea)
    return;

  this->data.maps[this->getActiveMapKey()].deaths++;
}

void SaveManager::updateCurrentLevel(const std::string &level) {
  if (this->activeSlot < 0 || !this->data.currentSession)
    return;
  if (this->data.currentSession->level == level)
    return;

  this->data.currentSession->level = level;
}

bool SaveManager::reachCheckpoint(const std::string &level) {
  if (this->activeSlot < 0 || !this->data.currentSession)
    return false;
  if (!this->data.currentSession->inArea)
    return false;

  this->data.currentSession->level = level;
  MapStats &stats = this->data.maps[this->getActiveMapKey()];
  if (!stats.checkpoints.insert(level).second)
    return true;

  return this->save();
}

bool SaveManager::getFlag(const std::string &flag) const {
  if (this->activeSlot < 0 || !this->data.currentSession)
    return false;

  return this->data.currentSession->flags.contains(flag);
}

void SaveManager::setFlag(const std::string &flag) {
  if (this->activeSlot < 0 || !this->data.currentSession)
    return;

  this->data.currentSession->flags.insert(flag);
}

void SaveManager::beginAreaSession() {
  if (this->activeSlot < 0)
    return;

  SaveSession session;
  session.mapKey = this->data.lastArea;
  session.inArea = true;
  this->data.currentSession = std::move(session);
}

bool SaveManager::startAreaSession(const std::string &mapKey) {
  if (this->activeSlot < 0 || mapKey.empty())
    return false;

  this->data.lastArea = mapKey;
  this->data.unlockedMaps.insert(mapKey);
  this->data.maps.try_emplace(mapKey);

  SaveSession session;
  session.mapKey = mapKey;
  session.inArea = true;
  this->data.currentSession = std::move(session);
  return true;
}

void SaveManager::completeCurrentArea() {
  if (this->activeSlot < 0)
    return;

  const std::string &mapKey = this->getActiveMapKey();
  this->data.maps[mapKey].completed = true;
  this->data.lastArea = mapKey;
  if (this->data.currentSession)
    this->data.currentSession->inArea = false;
}

bool SaveManager::isAreaCompleted() const {
  if (this->activeSlot < 0)
    return false;

  const auto it = this->data.maps.find(this->getActiveMapKey());
  return it != this->data.maps.end() && it->second.completed;
}

const std::string &SaveManager::getActiveMapKey() const {
  if (this->data.currentSession)
    return this->data.currentSession->mapKey;
  return this->data.lastArea;
}

} // namespace celeste::game

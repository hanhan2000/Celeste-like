#include "game/save/save_manager.h"

#include <utility>

namespace celeste::game {

namespace {

SaveSlotState toSlotState(SaveLoadStatus status) {
  switch (status) {
  case SaveLoadStatus::Loaded:
    return SaveSlotState::Ready;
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

SaveSlotInfo makeSlotInfo(const SaveLoadResult &result) {
  SaveSlotInfo info;
  info.state = toSlotState(result.status);
  info.usedBackup = result.usedBackup;
  if (result.status != SaveLoadStatus::Loaded)
    return info;

  const SaveData &save = result.data;
  info.playerName = save.playerName;
  info.areaKey =
      save.currentSession ? save.currentSession->mapKey : save.lastArea;
  info.totalDeaths = getTotalDeaths(save);
  info.totalPlayTimeSeconds = getTotalPlayTimeSeconds(save);
  info.assistMode = save.assistMode;
  info.variantMode = save.variantMode;
  return info;
}

} // namespace

SaveManager::SaveManager(std::filesystem::path directory)
    : store(std::move(directory)) {}

SaveSlotInfo SaveManager::inspect(int slot) const {
  return makeSlotInfo(this->store.load(slot));
}

SaveSlotInfo SaveManager::load(int slot) {
  SaveLoadResult result = this->store.load(slot);
  SaveSlotInfo info = makeSlotInfo(result);
  if (result.status != SaveLoadStatus::Loaded) {
    this->activeSlot = -1;
    this->data = SaveData{};
    return info;
  }

  this->data = std::move(result.data);
  this->activeSlot = slot;
  return info;
}

void SaveManager::startNew(int slot, const NewSaveSettings &settings) {
  if (!isValidSaveSlot(slot))
    return;

  this->data = SaveData{};
  if (!settings.playerName.empty())
    this->data.playerName = settings.playerName;
  this->data.assistMode = settings.assistMode;
  this->data.variantMode = settings.variantMode;
  // 新存档尚未进入区域；进入时由 beginAreaSession/startAreaSession 创建会话。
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

std::string SaveManager::getPlayerName() const {
  if (this->activeSlot < 0)
    return {};
  return this->data.playerName;
}

std::string SaveManager::getLastArea() const {
  if (this->activeSlot < 0)
    return {};
  return this->data.lastArea;
}

std::string SaveManager::getActiveAreaKey() const {
  if (this->activeSlot < 0)
    return {};
  return this->getActiveMapKey();
}

std::optional<SaveSessionInfo> SaveManager::getSession() const {
  if (this->activeSlot < 0 || !this->data.currentSession)
    return std::nullopt;

  const SaveSession &session = *this->data.currentSession;
  return SaveSessionInfo{session.mapKey, session.level, session.inArea};
}

bool SaveManager::hasResumableSession() const {
  if (this->activeSlot < 0 || !this->data.currentSession)
    return false;

  const SaveSession &session = *this->data.currentSession;
  if (!session.inArea)
    return false;

  const auto it = this->data.maps.find(session.mapKey);
  return it == this->data.maps.end() || !it->second.completed;
}

bool SaveManager::isAreaUnlocked(const std::string &mapKey) const {
  if (this->activeSlot < 0)
    return false;
  return this->data.unlockedMaps.contains(mapKey);
}

SaveAreaStats SaveManager::getAreaStats(const std::string &mapKey) const {
  SaveAreaStats stats;
  if (this->activeSlot < 0)
    return stats;

  const auto it = this->data.maps.find(mapKey);
  if (it == this->data.maps.end())
    return stats;

  stats.completed = it->second.completed;
  stats.deaths = it->second.deaths;
  stats.playTimeSeconds = it->second.playTimeSeconds;
  return stats;
}

bool SaveManager::getFlag(const std::string &flag) const {
  if (this->activeSlot < 0 || !this->data.currentSession)
    return false;

  return this->data.currentSession->flags.contains(flag);
}

std::set<std::string> SaveManager::getFlags() const {
  if (this->activeSlot < 0 || !this->data.currentSession)
    return {};

  return this->data.currentSession->flags;
}

void SaveManager::applySettings(bool assistMode, bool variantMode) {
  if (this->activeSlot < 0)
    return;

  this->data.assistMode = assistMode;
  this->data.variantMode = variantMode;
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

void SaveManager::leaveArea() {
  if (this->activeSlot < 0 || !this->data.currentSession)
    return;

  this->data.currentSession->inArea = false;
}

void SaveManager::clearSession() {
  if (this->activeSlot < 0)
    return;

  this->data.currentSession.reset();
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

const std::string &SaveManager::getActiveMapKey() const {
  if (this->data.currentSession)
    return this->data.currentSession->mapKey;
  return this->data.lastArea;
}

} // namespace celeste::game

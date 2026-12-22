#include "game/save/save_progress.h"

#include <utility>

namespace celeste::game {

namespace {

std::string strawberryKey(const std::string &levelName, int entityId) {
  return levelName + ":" + std::to_string(entityId);
}

} // namespace

SaveProgress::SaveProgress(std::string lastArea,
                           std::set<std::string> unlockedMaps,
                           std::map<std::string, MapStats> maps,
                           std::optional<SaveSession> currentSession)
    : lastArea(std::move(lastArea)), unlockedMaps(std::move(unlockedMaps)),
      maps(std::move(maps)), currentSession(std::move(currentSession)) {}

std::string SaveProgress::getLastAreaKey() const { return this->lastArea; }

std::string SaveProgress::getCurrentAreaKey() const {
  return this->getCurrentMapKey();
}

std::optional<SaveSessionSnapshot> SaveProgress::getCurrentSession() const {
  if (!this->currentSession)
    return std::nullopt;

  const SaveSession &session = *this->currentSession;
  return SaveSessionSnapshot{session.mapKey, session.level, session.inArea};
}

bool SaveProgress::canResumeArea() const {
  if (!this->currentSession)
    return false;

  const SaveSession &session = *this->currentSession;
  if (!session.inArea)
    return false;

  const auto it = this->maps.find(session.mapKey);
  return it == this->maps.end() || !it->second.completed;
}

bool SaveProgress::isAreaUnlocked(const std::string &areaKey) const {
  return this->unlockedMaps.contains(areaKey);
}

SaveAreaProgress
SaveProgress::getAreaProgress(const std::string &areaKey) const {
  SaveAreaProgress progress;

  const auto it = this->maps.find(areaKey);
  if (it == this->maps.end())
    return progress;

  progress.completed = it->second.completed;
  progress.deaths = it->second.deaths;
  progress.playTimeSeconds = it->second.playTimeSeconds;
  progress.strawberries =
      static_cast<int>(it->second.strawberries.size());
  progress.cassette = it->second.cassette;
  progress.goldenBerry = it->second.goldenBerry;
  progress.crystalHeart = it->second.crystalHeart;
  return progress;
}

bool SaveProgress::hasFlag(const std::string &flag) const {
  if (!this->currentSession)
    return false;

  return this->currentSession->flags.contains(flag);
}

std::set<std::string> SaveProgress::getSessionFlags() const {
  if (!this->currentSession)
    return {};

  return this->currentSession->flags;
}

void SaveProgress::recordPlayTime(double seconds) {
  if (seconds <= 0.0)
    return;
  if (!this->currentSession || !this->currentSession->inArea)
    return;

  this->maps[this->getCurrentMapKey()].playTimeSeconds += seconds;
}

void SaveProgress::recordDeath() {
  if (!this->currentSession || !this->currentSession->inArea)
    return;

  this->maps[this->getCurrentMapKey()].deaths++;
}

void SaveProgress::setCurrentLevel(const std::string &levelName) {
  if (!this->currentSession)
    return;
  if (this->currentSession->level == levelName)
    return;

  this->currentSession->level = levelName;
}

CheckpointResult
SaveProgress::recordCheckpoint(const std::string &levelName) {
  if (!this->currentSession || !this->currentSession->inArea)
    return CheckpointResult::NotInArea;

  this->currentSession->level = levelName;

  MapStats &stats = this->maps[this->getCurrentMapKey()];
  if (!stats.checkpoints.insert(levelName).second)
    return CheckpointResult::AlreadyRecorded;

  return CheckpointResult::Recorded;
}

void SaveProgress::setFlag(const std::string &flag) {
  if (!this->currentSession)
    return;

  this->currentSession->flags.insert(flag);
}

bool SaveProgress::hasStrawberry(const std::string &levelName,
                                 int entityId) const {
  const auto it = this->maps.find(this->getCurrentMapKey());
  if (it == this->maps.end())
    return false;

  return it->second.strawberries.contains(
      strawberryKey(levelName, entityId));
}

bool SaveProgress::recordStrawberry(const std::string &levelName,
                                    int entityId) {
  return this->maps[this->getCurrentMapKey()].strawberries.insert(
      strawberryKey(levelName, entityId)).second;
}

bool SaveProgress::hasCassette() const {
  const auto it = this->maps.find(this->getCurrentMapKey());
  return it != this->maps.end() && it->second.cassette;
}

bool SaveProgress::recordCassette() {
  MapStats &stats = this->maps[this->getCurrentMapKey()];
  if (stats.cassette)
    return false;
  stats.cassette = true;
  return true;
}

bool SaveProgress::hasGoldenBerry() const {
  const auto it = this->maps.find(this->getCurrentMapKey());
  return it != this->maps.end() && it->second.goldenBerry;
}

bool SaveProgress::recordGoldenBerry() {
  MapStats &stats = this->maps[this->getCurrentMapKey()];
  if (stats.goldenBerry)
    return false;
  stats.goldenBerry = true;
  return true;
}

bool SaveProgress::hasCrystalHeart() const {
  const auto it = this->maps.find(this->getCurrentMapKey());
  return it != this->maps.end() && it->second.crystalHeart;
}

bool SaveProgress::recordCrystalHeart() {
  MapStats &stats = this->maps[this->getCurrentMapKey()];
  if (stats.crystalHeart)
    return false;
  stats.crystalHeart = true;
  return true;
}

int SaveProgress::getTotalCrystalHearts() const {
  int total = 0;
  for (const auto &entry : this->maps)
    if (entry.second.crystalHeart)
      total++;

  return total;
}

bool SaveProgress::enterArea(const std::string &areaKey) {
  if (areaKey.empty())
    return false;

  this->lastArea = areaKey;
  this->unlockedMaps.insert(areaKey);
  this->maps.try_emplace(areaKey);

  SaveSession session;
  session.mapKey = areaKey;
  session.inArea = true;
  this->currentSession = std::move(session);
  return true;
}

bool SaveProgress::unlockArea(const std::string &areaKey) {
  if (areaKey.empty())
    return false;

  this->unlockedMaps.insert(areaKey);
  this->maps.try_emplace(areaKey);
  return true;
}

void SaveProgress::leaveArea() {
  if (!this->currentSession)
    return;

  this->currentSession->inArea = false;
}

void SaveProgress::discardSession() { this->currentSession.reset(); }

void SaveProgress::completeArea() {
  const std::string &areaKey = this->getCurrentMapKey();
  this->maps[areaKey].completed = true;
  this->lastArea = areaKey;
  if (this->currentSession)
    this->currentSession->inArea = false;
}

const std::string &SaveProgress::getCurrentMapKey() const {
  if (this->currentSession)
    return this->currentSession->mapKey;
  return this->lastArea;
}

} // namespace celeste::game

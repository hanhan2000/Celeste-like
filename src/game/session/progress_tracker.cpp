#include "game/session/progress_tracker.h"

#include "game/event/checkpoint_activated.h"
#include "game/event/player_dead.h"
#include "game/event/set_session_flag_requested.h"
#include "game/save/save.h"
#include "game/save/save_manager.h"

#include <cstdio>

namespace celeste::game {

ProgressTracker::ProgressTracker(SaveManager *saves,
                                 event::EventManager &events)
    : saves(saves) {
  this->subscriptions.push_back(events.subscribe<CheckpointActivatedEvent>(
      [this](const CheckpointActivatedEvent &event) {
        Save *save = this->activeSave();
        if (save == nullptr)
          return;

        if (save->getProgress().recordCheckpoint(event.getLevelName()) !=
            CheckpointResult::Recorded)
          return;

        if (!this->saves->save())
          std::fprintf(stderr, "保存检查点失败\n");
      }));

  this->subscriptions.push_back(
      events.subscribe<SetSessionFlagRequestedEvent>(
          [this](const SetSessionFlagRequestedEvent &event) {
            Save *save = this->activeSave();
            if (save != nullptr)
              save->getProgress().setFlag(event.getFlag());
          }));

  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &) {
        Save *save = this->activeSave();
        if (save != nullptr)
          save->getProgress().recordDeath();
      }));
}

ProgressTracker::~ProgressTracker() {
  this->subscriptions.clear();
}

Save *ProgressTracker::activeSave() const {
  if (this->saves == nullptr)
    return nullptr;

  return this->saves->getActive();
}

ProgressTracker::StartPoint ProgressTracker::beginSession() {
  StartPoint start{DEFAULT_MAP_ID, {}};
  Save *save = this->activeSave();
  if (save == nullptr)
    return start;

  SaveProgress &progress = save->getProgress();
  const auto session = progress.getCurrentSession();
  if (session && session->inArea) {
    start.mapKey = session->areaKey;
    start.startLevel = session->levelName;
    return start;
  }

  start.mapKey = progress.getLastAreaKey();
  progress.enterArea(start.mapKey);
  return start;
}

bool ProgressTracker::hasActiveSave() const {
  return this->activeSave() != nullptr;
}

void ProgressTracker::recordPlayTime(double seconds) {
  Save *save = this->activeSave();
  if (save != nullptr)
    save->getProgress().recordPlayTime(seconds);
}

void ProgressTracker::updateCurrentLevel(const std::string &levelName) {
  Save *save = this->activeSave();
  if (save != nullptr)
    save->getProgress().setCurrentLevel(levelName);
}

void ProgressTracker::completeArea() {
  Save *save = this->activeSave();
  if (save == nullptr)
    return;

  save->getProgress().completeArea();
  if (!this->saves->save())
    std::fprintf(stderr, "保存章节完成失败\n");
}

void ProgressTracker::leaveArea() {
  Save *save = this->activeSave();
  if (save != nullptr)
    save->getProgress().leaveArea();
}

void ProgressTracker::saveOnExit() {
  if (this->saves == nullptr || !this->saves->hasActiveSlot())
    return;

  if (!this->saves->save())
    std::fprintf(stderr, "保存进度失败\n");
}

std::set<std::string> ProgressTracker::getSessionFlags() const {
  Save *save = this->activeSave();
  if (save == nullptr)
    return {};

  return save->getProgress().getSessionFlags();
}

} // namespace celeste::game

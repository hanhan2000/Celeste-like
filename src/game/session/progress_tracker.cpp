#include "game/session/progress_tracker.h"

#include "game/event/checkpoint_activated.h"
#include "game/event/cassette_collected.h"
#include "game/event/crystal_heart_collected.h"
#include "game/event/golden_berry_collected.h"
#include "game/event/player_dash.h"
#include "game/event/player_dead.h"
#include "game/event/set_session_flag_requested.h"
#include "game/event/strawberry_collected.h"
#include "game/map/map_service.h"
#include "game/save/save.h"
#include "game/save/save_manager.h"
#include "game/session/session_flags.h"

#include <cstdio>

namespace celeste::game {

ProgressTracker::ProgressTracker(SaveManager *saves,
                                 event::EventManager &events, MapService *maps)
    : saves(saves), maps(maps) {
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

  this->subscriptions.push_back(events.subscribe<PlayerDashEvent>(
      [this](const PlayerDashEvent &) {
        Save *save = this->activeSave();
        if (save != nullptr)
          save->getProgress().setFlag(SESSION_FLAG_DASH_USED);
      }));

  this->subscriptions.push_back(events.subscribe<StrawberryCollectedEvent>(
      [this](const StrawberryCollectedEvent &event) {
        Save *save = this->activeSave();
        if (save == nullptr ||
            !save->getProgress().recordStrawberry(event.getLevelName(),
                                                  event.getEntityId()))
          return;

        if (!this->saves->save())
          std::fprintf(stderr, "保存草莓失败\n");
      }));

  this->subscriptions.push_back(events.subscribe<CassetteCollectedEvent>(
      [this](const CassetteCollectedEvent &) {
        Save *save = this->activeSave();
        if (save == nullptr || !save->getProgress().recordCassette())
          return;
        if (!this->saves->save())
          std::fprintf(stderr, "保存磁带失败\n");
      }));

  this->subscriptions.push_back(events.subscribe<GoldenBerryCollectedEvent>(
      [this](const GoldenBerryCollectedEvent &) {
        Save *save = this->activeSave();
        if (save == nullptr || !save->getProgress().recordGoldenBerry())
          return;
        if (!this->saves->save())
          std::fprintf(stderr, "保存金草莓失败\n");
      }));

  this->subscriptions.push_back(events.subscribe<CrystalHeartCollectedEvent>(
      [this](const CrystalHeartCollectedEvent &) {
        Save *save = this->activeSave();
        if (save == nullptr || !save->getProgress().recordCrystalHeart())
          return;
        if (!this->saves->save())
          std::fprintf(stderr, "保存红心失败\n");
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
    if (session->levelName.empty())
      progress.setFlag(SESSION_FLAG_STARTED_FROM_BEGINNING);
    return start;
  }

  start.mapKey = progress.getLastAreaKey();
  progress.enterArea(start.mapKey);
  progress.setFlag(SESSION_FLAG_STARTED_FROM_BEGINNING);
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

  const std::string areaKey = save->getProgress().getCurrentAreaKey();
  save->getProgress().completeArea();
  if (this->maps != nullptr) {
    const std::string next = this->maps->getNextMapKey(areaKey);
    if (!next.empty())
      save->getProgress().unlockArea(next);
  }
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

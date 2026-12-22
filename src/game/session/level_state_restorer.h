#pragma once

#include "engine/event/event_manager.h"

#include <vector>

namespace celeste::game {

class Save;
class SaveManager;

// 关卡激活时按存档进度恢复实现了 RestorableEntity 的实体
class LevelStateRestorer {
private:
  SaveManager *saves = nullptr;
  std::vector<event::EventManager::Subscription> subscriptions;

  Save *activeSave() const;

public:
  LevelStateRestorer(SaveManager *saves, event::EventManager &events);
  ~LevelStateRestorer();

  LevelStateRestorer(const LevelStateRestorer &) = delete;
  LevelStateRestorer &operator=(const LevelStateRestorer &) = delete;
};

} // namespace celeste::game

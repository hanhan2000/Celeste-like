#pragma once

#include "engine/event/event_manager.h"

#include <set>
#include <string>
#include <vector>

namespace celeste::game {

class Save;
class SaveManager;
class MapService;

// 玩法会话的进度规则：把玩法事件落成 SaveProgress 变更，并决定何时写盘
class ProgressTracker {
public:
  struct StartPoint {
    std::string mapKey;
    std::string startLevel;
  };

private:
  SaveManager *saves = nullptr;
  MapService *maps = nullptr;
  std::vector<event::EventManager::Subscription> subscriptions;

  Save *activeSave() const;

public:
  ProgressTracker(SaveManager *saves, event::EventManager &events,
                  MapService *maps = nullptr);
  ~ProgressTracker();

  ProgressTracker(const ProgressTracker &) = delete;
  ProgressTracker &operator=(const ProgressTracker &) = delete;

  // 读取当前会话；没有可恢复会话时进入 lastArea 并开启新会话
  StartPoint beginSession();
  bool hasActiveSave() const;
  void recordPlayTime(double seconds);
  void updateCurrentLevel(const std::string &levelName);
  // 记录章节完成并尝试写盘；写盘失败只打印错误，不阻止后续转场
  void completeArea();
  void leaveArea();
  void saveOnExit();
  std::set<std::string> getSessionFlags() const;
};

} // namespace celeste::game

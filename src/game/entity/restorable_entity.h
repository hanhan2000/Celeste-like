#pragma once

namespace celeste::game {

class SaveProgress;

// 可由存档进度恢复自身状态的实体
class RestorableEntity {
public:
  virtual ~RestorableEntity() = default;

  virtual void restoreFromSave(const SaveProgress &progress) = 0;
};

} // namespace celeste::game

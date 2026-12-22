#pragma once

namespace celeste::scene {

enum class ProcessMode {
  // 跟随父节点策略；在 Scene 上等价于 Pausable
  Inherit,
  // 未暂停时参与帧更新
  Pausable,
  // 仅暂停时参与帧更新
  WhenPaused,
  // 无论是否暂停都参与帧更新
  Always,
  // 永不参与帧更新
  Disabled,
};

inline ProcessMode resolveProcessMode(ProcessMode mode,
                                      ProcessMode inherited) {
  if (mode != ProcessMode::Inherit)
    return mode;

  return inherited == ProcessMode::Inherit ? ProcessMode::Pausable
                                          : inherited;
}

inline bool allowsProcess(ProcessMode mode, bool paused) {
  switch (mode) {
  case ProcessMode::Inherit:
  case ProcessMode::Pausable:
    return !paused;
  case ProcessMode::WhenPaused:
    return paused;
  case ProcessMode::Always:
    return true;
  case ProcessMode::Disabled:
    return false;
  }

  return false;
}

} // namespace celeste::scene

#pragma once

#include "action.h"

#include <functional>
#include <unordered_map>
#include <vector>

class InputMapping {
private:
  // 如果出现组合键，此处存储方式需要变更
  std::unordered_map<KeyCode, std::vector<Action>> actions;

public:
  InputMapping() = default;

  InputMapping(const InputMapping &) = delete;
  InputMapping &operator=(const InputMapping &) = delete;

  void bind(KeyCode key, std::vector<Action> actions);

  void bind(KeyCode key, Action action);

  /**
   * 绑定按键操作(默认 HOLD 状态，PRESS 和 RELEASE 无触发效果)
   */
  void bind(KeyCode key, std::function<void()> handler);

  void unbind(KeyCode key);

  void clear();

  void releaseAll();

  std::vector<Action> *getBind(KeyCode key) {
    if (this->actions.empty() || !this->actions.contains(key))
      return nullptr;

    return &this->actions.at(key);
  }

  std::unordered_map<KeyCode, std::vector<Action>> &getBinds() {
    return this->actions;
  }
};

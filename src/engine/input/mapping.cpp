#include "mapping.h"

#include "engine/input/action.h"
#include <functional>
#include <iterator>
#include <vector>

namespace celeste::input {

void InputMapping::bind(KeyCode key, std::vector<Action> actions) {
  auto &vec = this->actions[std::move(key)];

  vec.reserve(vec.size() + actions.size());
  vec.insert(vec.end(), std::make_move_iterator(actions.begin()),
             std::make_move_iterator(actions.end()));
}

void InputMapping::bind(KeyCode key, Action action) {
  this->actions[std::move(key)].push_back(std::move(action));
}

void InputMapping::bind(KeyCode key, std::function<void()> handler) {
  Action action;
  action.set(ActionType::HOLD, handler);
  this->actions[std::move(key)].push_back(action);
}

void InputMapping::unbind(KeyCode key) { this->actions.erase(key); }

void InputMapping::clear() { this->actions.clear(); }

void InputMapping::releaseAll() {
  for (auto &[key, actions] : this->actions) {
    (void)key;
    for (Action &action : actions)
      action.update(false);
  }
}

void InputMapping::update(const std::function<bool(KeyCode)> &isPressed,
                          std::vector<std::function<void()>> &callbacks) {
  for (auto &[key, actions] : this->actions) {
    const bool pressed = isPressed(key);
    for (Action &action : actions)
      action.update(pressed, callbacks);
  }
}

} // namespace celeste::input

#pragma once

#include "engine/input/input_router.h"

#include <functional>
#include <optional>

namespace celeste::scene {
class Scene;
class SceneManager;
} // namespace celeste::scene

namespace celeste::game {

enum class PauseAction;

class PauseMenuController {
public:
  using ActionHandler = std::function<void(PauseAction)>;

private:
  scene::Scene &scene;
  input::InputRouter &input;
  scene::SceneManager &scenes;
  std::function<void()> onPause;
  ActionHandler onAction;

  std::optional<input::InputRouter::Barrier> barrier;
  bool paused = false;

  void close(PauseAction action);
  void playUiSound(const char *path);

public:
  PauseMenuController(scene::Scene &scene, input::InputRouter &input,
                      scene::SceneManager &scenes,
                      std::function<void()> onPause,
                      ActionHandler onAction);
  ~PauseMenuController();

  PauseMenuController(const PauseMenuController &) = delete;
  PauseMenuController &operator=(const PauseMenuController &) = delete;

  void open();
};

} // namespace celeste::game

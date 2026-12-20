#pragma once

namespace celeste::core {
class Camera2D;
}

namespace celeste::game {

class Map;

class LevelTransition {
private:
  static constexpr float CAMERA_TRANSITION_DURATION = 0.65f;

  Map &map;
  core::Camera2D &camera;

  bool cameraStarted = false;

public:
  LevelTransition(Map &map, core::Camera2D &camera);

  void update();
};

} // namespace celeste::game

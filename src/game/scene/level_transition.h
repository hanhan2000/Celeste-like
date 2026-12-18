#pragma once

class Camera2D;
class Map;

class LevelTransition {
private:
  static constexpr float CAMERA_TRANSITION_DURATION = 0.65f;

  Map &map;
  Camera2D &camera;

  bool cameraStarted = false;

public:
  LevelTransition(Map &map, Camera2D &camera);

  void update();
};

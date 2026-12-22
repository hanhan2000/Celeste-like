#pragma once

#include "engine/event/event_manager.h"

#include <memory>
#include <vector>

namespace celeste::core {
class Time;
}

namespace celeste::input {
class InputRouter;
}

namespace celeste::game {

class BirdEndingRequestedEvent;
class CameraZoom;
class CutsceneRunner;
class Dialogue;
class GameScene;
class GrannyTalkRequestedEvent;
class MapEventTriggeredEvent;

// 过场触发与运行：监听实体请求，创建对应剧本
class CutsceneDirector {
private:
  GameScene &scene;
  Dialogue &dialogue;
  CameraZoom &camera;
  core::Time &time;
  std::unique_ptr<CutsceneRunner> runner;
  std::vector<event::EventManager::Subscription> subscriptions;

  void onGrannyTalkRequested(const GrannyTalkRequestedEvent &event);
  void onBirdEndingRequested(const BirdEndingRequestedEvent &event);
  void onMapEventTriggered(const MapEventTriggeredEvent &event);

public:
  CutsceneDirector(GameScene &scene, Dialogue &dialogue, CameraZoom &camera,
                   core::Time &time, input::InputRouter &input,
                   event::EventManager &events);
  ~CutsceneDirector();

  CutsceneDirector(const CutsceneDirector &) = delete;
  CutsceneDirector &operator=(const CutsceneDirector &) = delete;

  void update(float dt);
  void skip();
  bool isPlaying() const;
};

} // namespace celeste::game

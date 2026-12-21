#pragma once

#include "engine/cutscene/cutscene.h"
#include "engine/input/input_router.h"
#include "engine/script/task.h"

#include <memory>
#include <optional>

namespace celeste::cutscene {

// 场景内置的过场播放器：同一时刻只允许一个过场
class CutscenePlayer {
private:
  struct Active {
    std::unique_ptr<Cutscene> cutscene;
    script::Task task;
    std::optional<input::InputRouter::Barrier> inputBarrier;
  };

  input::InputRouter &inputRouter;
  std::unique_ptr<Active> active;
  bool skipRequested = false;

  void finish(bool skipped);

public:
  explicit CutscenePlayer(input::InputRouter &inputRouter);
  ~CutscenePlayer();

  CutscenePlayer(const CutscenePlayer &) = delete;
  CutscenePlayer &operator=(const CutscenePlayer &) = delete;

  bool play(std::unique_ptr<Cutscene> cutscene);
  void skip();
  void update(float dt);

  bool isPlaying() const { return this->active != nullptr; }
};

} // namespace celeste::cutscene

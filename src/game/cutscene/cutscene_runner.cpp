#include "game/cutscene/cutscene_runner.h"

#include <utility>

namespace celeste::game {

CutsceneRunner::CutsceneRunner(input::InputRouter &inputRouter,
                               script::TaskRunner &taskRunner)
    : inputRouter(inputRouter), taskRunner(taskRunner) {}

CutsceneRunner::~CutsceneRunner() {
  this->finish(true);
}

bool CutsceneRunner::play(std::unique_ptr<script::Script> script) {
  if (script == nullptr || this->active != nullptr)
    return false;

  auto active = std::make_unique<Active>();
  active->script = std::move(script);
  active->inputBarrier.emplace(this->inputRouter.barrier());
  this->active = std::move(active);
  this->active->task =
      this->taskRunner.start(this->active->script->run());
  this->skipRequested = false;
  return true;
}

void CutsceneRunner::skip() {
  if (this->active == nullptr)
    return;

  this->skipRequested = true;
}

void CutsceneRunner::update() {
  if (this->active == nullptr)
    return;

  if (this->skipRequested) {
    this->skipRequested = false;
    this->finish(true);
    return;
  }

  if (this->active->task.isDone())
    this->finish(false);
}

void CutsceneRunner::finish(bool skipped) {
  if (this->active == nullptr)
    return;

  std::unique_ptr<Active> ended = std::move(this->active);
  ended->task.cancel();
  ended->script->onEnd(skipped);
  ended->inputBarrier.reset();
}

} // namespace celeste::game

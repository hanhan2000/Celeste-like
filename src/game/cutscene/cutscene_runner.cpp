#include "game/cutscene/cutscene_runner.h"

#include <utility>

namespace celeste::game {

CutsceneRunner::CutsceneRunner(input::InputRouter &inputRouter)
    : inputRouter(inputRouter) {}

CutsceneRunner::~CutsceneRunner() {
  this->finish(true);
}

bool CutsceneRunner::play(std::unique_ptr<script::Script> script) {
  if (script == nullptr || this->active != nullptr)
    return false;

  auto active = std::make_unique<Active>();
  active->script = std::move(script);
  active->task = active->script->run();
  active->inputBarrier.emplace(this->inputRouter.barrier());
  this->skipRequested = false;
  this->active = std::move(active);
  return true;
}

void CutsceneRunner::skip() {
  if (this->active == nullptr)
    return;

  this->skipRequested = true;
}

void CutsceneRunner::update(float dt) {
  if (this->active == nullptr)
    return;

  if (this->skipRequested) {
    this->skipRequested = false;
    this->finish(true);
    return;
  }

  const bool finished = this->active->task.update(dt);

  if (this->skipRequested) {
    this->skipRequested = false;
    this->finish(true);
    return;
  }

  if (finished)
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

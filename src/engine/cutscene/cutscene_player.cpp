#include "engine/cutscene/cutscene_player.h"

#include <utility>

namespace celeste::cutscene {

CutscenePlayer::CutscenePlayer(input::InputRouter &inputRouter)
    : inputRouter(inputRouter) {}

CutscenePlayer::~CutscenePlayer() = default;

bool CutscenePlayer::play(std::unique_ptr<Cutscene> cutscene) {
  if (cutscene == nullptr || this->active != nullptr)
    return false;

  auto active = std::make_unique<Active>();
  active->cutscene = std::move(cutscene);
  active->task = active->cutscene->run();
  active->inputBarrier.emplace(this->inputRouter.barrier());
  this->skipRequested = false;
  this->active = std::move(active);
  return true;
}

void CutscenePlayer::skip() {
  if (this->active == nullptr)
    return;

  this->skipRequested = true;
}

void CutscenePlayer::update(float dt) {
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

void CutscenePlayer::finish(bool skipped) {
  if (this->active == nullptr)
    return;

  // 先销毁协程（嵌套 Task 及局部对象随之析构），再交给内容清理
  std::unique_ptr<Active> ended = std::move(this->active);
  ended->task.cancel();
  ended->cutscene->onEnd(skipped);
  ended->inputBarrier.reset();
}

} // namespace celeste::cutscene

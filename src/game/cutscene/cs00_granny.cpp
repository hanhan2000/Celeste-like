#include "game/cutscene/cs00_granny.h"

#include "game/dialogue/dialogue.h"
#include "game/entity/npc/npc00_granny.h"
#include "game/entity/player/player.h"
#include "game/render/camera_zoom.h"

#include <cmath>
#include <cstdio>

namespace celeste::game {

namespace {

constexpr float ONE_FRAME = 1.0f / 60.0f;

} // namespace

Cs00Granny::Cs00Granny(Player &player, NPC00Granny &granny,
                       Dialogue &dialogue, CameraZoom &camera)
    : player(player), granny(granny), dialogue(dialogue), camera(camera) {}

script::Task Cs00Granny::run() {
  if (std::abs(this->player.getFoot().getX() - this->granny.getX()) < 20.0f)
    co_await this->player.walkTo(this->granny.getX() - 48.0f, true);

  this->player.setDirection(Direction::RIGHT);
  co_await script::wait(0.5f);

  co_await this->dialogue.say(
      "dialogue/prologue.json", "CH0_GRANNY",
      [this](const std::string &triggerId) -> script::Task {
        co_await this->runTrigger(triggerId);
      });

  this->camera.zoomBack(0.5f);
  co_await script::waitUntil([this] { return !this->camera.isAnimating(); });
}

script::Task Cs00Granny::runTrigger(const std::string &triggerId) {
  if (triggerId == "granny_meet") {
    co_await this->meet();
    co_return;
  }

  if (triggerId == "granny_run_along") {
    co_await this->runAlong();
    co_return;
  }

  if (triggerId == "granny_laugh_and_air_quotes") {
    co_await this->laughAndAirQuotes();
    co_return;
  }

  if (triggerId == "granny_laugh") {
    co_await this->laugh();
    co_return;
  }

  if (triggerId == "granny_stop_laughing") {
    co_await this->stopLaughing();
    co_return;
  }

  if (triggerId == "granny_ominous_zoom") {
    co_await this->ominousZoom();
    co_return;
  }

  if (triggerId == "granny_pan_to_madeline") {
    co_await this->panToMadeline();
    co_return;
  }

  std::fprintf(stderr, "未知对话触发脚本: %s\n", triggerId.c_str());
}

script::Task Cs00Granny::meet() {
  co_await script::wait(0.25f);
  this->granny.facePlayer();
  co_await this->player.walkTo(this->granny.getX() - 20.0f, true);
  this->player.setDirection(Direction::RIGHT);
  co_await script::wait(0.8f);
}

script::Task Cs00Granny::runAlong() {
  co_await this->player.walkTo(this->granny.getX() + 48.0f, true);
  co_await script::wait(0.8f);
  this->player.setDirection(Direction::LEFT);
  co_await script::wait(0.4f);
  this->granny.faceRight();
  this->camera.zoomTo({210.0f, 90.0f}, 2.0f, 0.5f);
  co_await script::wait(0.2f);
}

script::Task Cs00Granny::laughAndAirQuotes() {
  co_await script::wait(0.6f);
  this->granny.setLaughFirstPhrase(true);
  this->granny.play(GrannyPose::Laugh, true);
  co_await script::wait(2.0f);
  this->granny.play(GrannyPose::AirQuotes);
}

script::Task Cs00Granny::laugh() {
  this->granny.setLaughFirstPhrase(false);
  co_await script::wait(ONE_FRAME);
  this->granny.play(GrannyPose::Laugh, true);
}

script::Task Cs00Granny::stopLaughing() {
  this->granny.play(GrannyPose::Idle);
  co_return;
}

script::Task Cs00Granny::ominousZoom() {
  this->camera.zoomAcross({210.0f, 100.0f}, 4.0f, 3.0f);
  this->granny.play(GrannyPose::Idle);
  co_await script::wait(0.2f);
}

script::Task Cs00Granny::panToMadeline() {
  co_await script::waitUntil([this] { return !this->camera.isAnimating(); });
  co_await script::wait(0.2f);
  this->camera.zoomAcross({210.0f, 90.0f}, 2.0f, 0.5f);
  co_await script::wait(0.2f);
}

void Cs00Granny::onEnd(bool skipped) {
  (void)skipped;

  this->dialogue.close();
  this->player.forceMove(0, 0.0f);
  this->player.setDirection(Direction::LEFT);
  this->player.setFootX(this->granny.getX() + 48.0f);
  this->granny.finishTalking();
  this->granny.faceRight();
  this->granny.play(GrannyPose::Laugh, true);
  this->camera.reset();
}

} // namespace celeste::game

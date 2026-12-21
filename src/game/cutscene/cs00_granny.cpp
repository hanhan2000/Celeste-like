#include "game/cutscene/cs00_granny.h"

#include "game/dialogue/dialogue.h"
#include "game/entity/npc00_granny.h"
#include "game/entity/player.h"
#include "game/render/camera_zoom.h"

#include <cmath>

namespace celeste::game {

namespace {

constexpr float ONE_FRAME = 1.0f / 60.0f;

} // namespace

Cs00Granny::Cs00Granny(Player &player, NPC00Granny &granny,
                       Dialogue &dialogue, CameraZoom &zoom)
    : player(player), granny(granny), dialogue(dialogue), zoom(zoom) {}

script::Task Cs00Granny::run() {
  if (std::abs(this->player.getFoot().getX() - this->granny.getX()) < 20.0f)
    co_await this->player.walkTo(this->granny.getX() - 48.0f, true);

  this->player.setDirection(Direction::RIGHT);
  co_await script::wait(0.5f);

  co_await this->dialogue.say(
      "CH0_GRANNY",
      [this](int index) { return this->trigger(index); });

  this->zoom.zoomBack(0.5f);
  co_await script::waitUntil([this] { return !this->zoom.isAnimating(); });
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
  this->zoom.zoomTo({210.0f, 90.0f}, 2.0f, 0.5f);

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
  this->zoom.zoomAcross({210.0f, 100.0f}, 4.0f, 3.0f);
  this->granny.play(GrannyPose::Idle);

  co_await script::wait(0.2f);
}

script::Task Cs00Granny::panToMaddy() {
  co_await script::waitUntil([this] { return !this->zoom.isAnimating(); });
  co_await script::wait(0.2f);

  this->zoom.zoomAcross({210.0f, 90.0f}, 2.0f, 0.5f);
  co_await script::wait(0.2f);
}

script::Task Cs00Granny::trigger(int index) {
  switch (index) {
  case 0:
    co_await this->meet();
    break;
  case 1:
    co_await this->runAlong();
    break;
  case 2:
    co_await this->laughAndAirQuotes();
    break;
  case 3:
    co_await this->laugh();
    break;
  case 4:
    co_await this->stopLaughing();
    break;
  case 5:
    co_await this->ominousZoom();
    break;
  case 6:
    co_await this->panToMaddy();
    break;
  default:
    break;
  }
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

  this->zoom.reset();
}

} // namespace celeste::game

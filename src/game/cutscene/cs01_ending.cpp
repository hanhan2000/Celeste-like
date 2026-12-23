#include "game/cutscene/cs01_ending.h"

#include "engine/script/task.h"
#include "game/dialogue/dialogue.h"
#include "game/entity/decorator/bonfire.h"
#include "game/entity/player/player.h"
#include "game/scene/game/game_scene.h"

namespace celeste::game {

namespace {

constexpr const char *ENDING_DIALOGUE = "dialogue/chapter1.json";
constexpr float BONFIRE_OFFSET = 40.0f;
constexpr float REST_SECONDS = 2.0f;

} // namespace

Cs01Ending::Cs01Ending(GameScene &scene, Player &player, Dialogue &dialogue,
                       Bonfire *bonfire)
    : scene(scene), player(player), dialogue(dialogue), bonfire(bonfire) {}

script::Task Cs01Ending::run() {
  if (this->bonfire != nullptr)
    co_await this->player.walkTo(this->bonfire->getX() + BONFIRE_OFFSET, true);

  this->player.setFrozen(true);
  this->player.setDirection(Direction::LEFT);

  co_await this->dialogue.say(ENDING_DIALOGUE, "CH1_END");
  if (this->bonfire != nullptr)
    this->bonfire->setLit(true);

  co_await script::wait(REST_SECONDS);
}

void Cs01Ending::onEnd(bool skipped) {
  (void)skipped;

  this->dialogue.close();
  if (!this->player.isDead()) {
    this->player.getInput().setJumpPressed(false);
    this->player.getInput().setDashPressed(false);
    this->player.consumeJumpBuffer();
    this->player.consumeDashBuffer();
    this->player.setFrozen(false);
    this->player.playAnimation("idle");
  }

  this->scene.completeArea();
}

} // namespace celeste::game

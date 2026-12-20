#include "game/cutscene/cs00_granny.h"

#include "game/dialogue/dialogue.h"
#include "game/entity/npc00_granny.h"
#include "game/entity/player.h"

#include <string>
#include <variant>

namespace celeste::game {

namespace {

script::CommandRegistry makeCommands(Player &player, NPC00Granny &granny,
                                     Dialogue &dialogue) {
  script::CommandRegistry commands;

  commands.add("wait", [](const script::Args &args) -> script::Task {
    co_await script::wait(std::get<float>(args.at("seconds")));
  });

  commands.add("player.walk_to_granny",
               [&player, &granny](const script::Args &args) -> script::Task {
                 const float offset = std::get<float>(args.at("offset"));
                 co_await player.walkTo(granny.getX() + offset);
               });

  commands.add("player.face_granny",
               [&player, &granny](const script::Args &) -> script::Task {
                 const float dx = granny.getX() - player.getFoot().getX();
                 player.setDirection(dx >= 0.0f ? Direction::RIGHT
                                                : Direction::LEFT);
                 co_return;
               });

  commands.add("dialogue.say",
               [&dialogue](const script::Args &args) -> script::Task {
                 co_await dialogue.say(std::get<std::string>(args.at("key")));
               });

  return commands;
}

} // namespace

Cs00Granny::Cs00Granny(const script::ScriptAsset &asset, Player &player,
                       NPC00Granny &granny, Dialogue &dialogue)
    : cutscene::ScriptCutscene(asset, makeCommands(player, granny, dialogue)),
      player(player), granny(granny), dialogue(dialogue) {}

void Cs00Granny::onEnd(bool skipped) {
  (void)skipped;
  this->dialogue.close();
  this->player.forceMove(0, 0.0f);
  this->granny.finishTalking();
}

} // namespace celeste::game

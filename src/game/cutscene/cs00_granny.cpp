#include "game/cutscene/cs00_granny.h"

#include "game/dialogue/dialogue.h"
#include "game/entity/npc00_granny.h"
#include "game/entity/player.h"

#include <cstdio>
#include <string>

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

  commands.add("granny.play",
               [&granny](const script::Args &args) -> script::Task {
                 const std::string &animation =
                     std::get<std::string>(args.at("animation"));

                 if (animation == "laugh") {
                   const auto firstPhrase = args.find("first_phrase");
                   granny.setLaughFirstPhrase(
                       firstPhrase != args.end() &&
                       std::get<bool>(firstPhrase->second));
                   granny.play(GrannyPose::Laugh);
                 } else if (animation == "idle")
                   granny.play(GrannyPose::Idle);
                 else if (animation == "airQuotes")
                   granny.play(GrannyPose::AirQuotes);
                 else if (animation == "pointCane")
                   granny.play(GrannyPose::PointCane);
                 else
                   std::fprintf(stderr, "未知 granny 动画: %s\n",
                                animation.c_str());

                 co_return;
               });

  commands.add("granny.face_player",
               [&granny](const script::Args &) -> script::Task {
                 granny.facePlayer();
                 co_return;
               });

  commands.add("granny.face_right",
               [&granny](const script::Args &) -> script::Task {
                 granny.faceRight();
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
  this->granny.faceRight();
  this->granny.play(GrannyPose::Laugh);
}

} // namespace celeste::game

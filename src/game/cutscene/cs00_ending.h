#pragma once

#include "game/cutscene/prologue_ending_stage.h"
#include "engine/script/script.h"

namespace celeste::core {
class Time;
}

namespace celeste::game {

class BirdNPC;
class Bridge;
class GameScene;
class Player;

class Cs00Ending final : public script::Script {
private:
  Player &player;
  BirdNPC &bird;
  Bridge *bridge;
  core::Time &time;
  GameScene &scene;

  PrologueEndingStage stage;

  script::Task runTutorial();
  script::Task runEndingSequence();

public:
  Cs00Ending(Player &player, BirdNPC &bird, Bridge *bridge,
             core::Time &time, GameScene &scene);
  ~Cs00Ending() override;

  script::Task run() override;
  void onEnd(bool skipped) override;
};

} // namespace celeste::game

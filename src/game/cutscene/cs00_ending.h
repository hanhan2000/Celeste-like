#pragma once

#include "engine/cutscene/cutscene.h"
#include "engine/script/task.h"

namespace celeste::core {
class Time;
}

namespace celeste::scene {
class Scene;
}

namespace celeste::game {

class BirdNPC;
class BirdTutorialLayer;
class Bridge;
class Player;

class Cs00Ending : public cutscene::Cutscene {
private:
  Player &player;
  BirdNPC &bird;
  Bridge *bridge;
  core::Time &time;
  scene::Scene *scene;

  BirdTutorialLayer *tutorial = nullptr;
  bool tutorialOpen = false;

  script::Task runTutorial();
  void closeTutorial();

public:
  Cs00Ending(Player &player, BirdNPC &bird, Bridge *bridge,
             core::Time &time);

  script::Task run() override;
  void onEnd(bool skipped) override;
};

} // namespace celeste::game

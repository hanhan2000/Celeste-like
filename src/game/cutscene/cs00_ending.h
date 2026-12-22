#pragma once

#include "engine/script/script.h"

#include <memory>

namespace celeste::core {
class Time;
}

namespace celeste::effect {
class ScreenEffects;
}

namespace celeste::game {

class BirdNPC;
class BirdTutorialLayer;
class Bridge;
class GameScene;
class HiresSnow;
class Player;
class PrologueEndingLayer;
class TitleOverlay;

class Cs00Ending final : public script::Script {
private:
  Player &player;
  BirdNPC &bird;
  Bridge *bridge;
  core::Time &time;
  GameScene &scene;

  BirdTutorialLayer *tutorial = nullptr;
  bool tutorialOpen = false;

  PrologueEndingLayer *endingLayer = nullptr;
  bool endingLayerOpen = false;
  std::unique_ptr<effect::ScreenEffects> endingEffects;
  HiresSnow *endingSnow = nullptr;
  TitleOverlay *endingOverlay = nullptr;

  script::Task runTutorial();
  script::Task runEndingSequence();
  void startEndingPresentation();
  void stopEndingPresentation();
  void closeTutorial();

public:
  Cs00Ending(Player &player, BirdNPC &bird, Bridge *bridge,
             core::Time &time, GameScene &scene);
  ~Cs00Ending() override;

  script::Task run() override;
  void onEnd(bool skipped) override;
};

} // namespace celeste::game

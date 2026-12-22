#pragma once

#include "engine/script/script.h"

namespace celeste::game {

class Bonfire;
class Dialogue;
class GameScene;
class Player;

class Cs01Ending final : public script::Script {
private:
  GameScene &scene;
  Player &player;
  Dialogue &dialogue;
  Bonfire *bonfire = nullptr;

public:
  Cs01Ending(GameScene &scene, Player &player, Dialogue &dialogue,
             Bonfire *bonfire);
  ~Cs01Ending() override = default;

  script::Task run() override;
  void onEnd(bool skipped) override;
};

} // namespace celeste::game

#pragma once

#include "engine/script/script.h"

#include <string>

namespace celeste::game {

class CameraZoom;
class Dialogue;
class NPC00Granny;
class Player;

class Cs00Granny final : public script::Script {
private:
  Player &player;
  NPC00Granny &granny;
  Dialogue &dialogue;
  CameraZoom &camera;

  script::Task meet();
  script::Task runAlong();
  script::Task laughAndAirQuotes();
  script::Task laugh();
  script::Task stopLaughing();
  script::Task ominousZoom();
  script::Task panToMadeline();
  script::Task runTrigger(const std::string &triggerId);

public:
  Cs00Granny(Player &player, NPC00Granny &granny, Dialogue &dialogue,
             CameraZoom &camera);

  script::Task run() override;
  void onEnd(bool skipped) override;
};

} // namespace celeste::game

#pragma once

#include "engine/cutscene/cutscene.h"
#include "engine/script/task.h"

namespace celeste::game {

class CameraZoom;
class Dialogue;
class NPC00Granny;
class Player;

class Cs00Granny : public cutscene::Cutscene {
private:
  Player &player;
  NPC00Granny &granny;
  Dialogue &dialogue;
  CameraZoom &zoom;

  script::Task meet();
  script::Task runAlong();
  script::Task laughAndAirQuotes();
  script::Task laugh();
  script::Task stopLaughing();
  script::Task ominousZoom();
  script::Task panToMaddy();
  script::Task trigger(int index);

public:
  Cs00Granny(Player &player, NPC00Granny &granny, Dialogue &dialogue,
             CameraZoom &zoom);

  script::Task run() override;
  void onEnd(bool skipped) override;
};

} // namespace celeste::game

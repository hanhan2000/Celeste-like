#pragma once

#include "engine/cutscene/script_cutscene.h"

namespace celeste::game {

class Dialogue;
class NPC00Granny;
class Player;

class Cs00Granny : public cutscene::ScriptCutscene {
private:
  Player &player;
  NPC00Granny &granny;
  Dialogue &dialogue;

public:
  Cs00Granny(const script::ScriptAsset &asset, Player &player,
             NPC00Granny &granny, Dialogue &dialogue);

  void onEnd(bool skipped) override;
};

} // namespace celeste::game

#pragma once

#include "engine/asset/texture.h"
#include "engine/entity/entity2d.h"
#include "engine/math/vec.h"

namespace celeste::script {
class ScriptAsset;
}

namespace celeste::game {

class Dialogue;
class Level;
class Player;

class NPC00Granny : public entity::Entity2D {
private:
  Level &level;
  Player &player;
  asset::Subtexture frame;
  script::ScriptAsset *script = nullptr;
  Dialogue *dialogue = nullptr;
  bool talking = false;
  bool talked = false;

public:
  NPC00Granny(Level &level, Player &player, math::Vec2 position);

  void onAttach() override;
  void update(float dt) override;
  void draw(render::Canvas2D &canvas) override;

  void finishTalking();
};

} // namespace celeste::game

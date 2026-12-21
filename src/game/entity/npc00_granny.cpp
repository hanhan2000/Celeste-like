#include "game/entity/npc00_granny.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "engine/script/script_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/cutscene/cs00_granny.h"
#include "game/dialogue/dialogue.h"
#include "game/entity/player.h"
#include "game/map/level.h"
#include "game/render/depth.h"

#include <cmath>
#include <memory>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;
using namespace celeste::scene;
using namespace celeste::script;

NPC00Granny::NPC00Granny(Level &level, Player &player, Vec2 position)
    : level(level), player(player) {
  this->getTransform().setPosition(position);
}

void NPC00Granny::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  TextureAtlas *atlas =
      scene->getAssets().load<TextureAtlas>("atlases/Gameplay0/index.json");
  if (atlas != nullptr) {
    const Subtexture *source = atlas->get("characters/oldlady/idle00");
    if (source != nullptr)
      this->frame = *source;
  }

  this->script =
      scene->getAssets().load<ScriptAsset>("cutscene/ch0_granny.json");
  this->dialogue = scene->getService<Dialogue>();
}

void NPC00Granny::update(float dt) {
  (void)dt;
  if (this->talking || this->talked)
    return;
  if (this->script == nullptr || this->dialogue == nullptr)
    return;

  const Player &player = this->player;
  if (!player.getController().isGrounded())
    return;

  const float playerX = player.getFoot().getX();
  const float grannyX = this->getX();
  const Direction facing =
      grannyX >= playerX ? Direction::RIGHT : Direction::LEFT;
  if (player.getDirection() != facing)
    return;

  const float minX = static_cast<float>(this->level.getAsset().getX()) + 96.0f;
  if (playerX < minX || playerX > grannyX + 16.0f)
    return;
  if (std::abs(player.getFoot().getY() - this->getY()) >= 4.0f)
    return;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  if (!scene->playCutscene(std::make_unique<Cs00Granny>(
          *this->script, this->player, *this, *this->dialogue)))
    return;

  this->talking = true;
}

void NPC00Granny::draw(Canvas2D &canvas) {
  if (this->frame.isEmpty())
    return;

  canvas.draw(this->frame,
              this->getX() - this->frame.getSourceWidth() * 0.5f,
              this->getY() - this->frame.getSourceHeight(), Color::WHITE,
              static_cast<int>(GameDepth::NPC));
}

void NPC00Granny::finishTalking() {
  this->talking = false;
  this->talked = true;
}

} // namespace celeste::game

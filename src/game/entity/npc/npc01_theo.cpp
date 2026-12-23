#include "game/entity/npc/npc01_theo.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/dialogue/dialogue.h"
#include "game/entity/player/player.h"
#include "game/map/room.h"
#include "game/render/depth.h"

#include <algorithm>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *THEO_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *DIALOGUE_PATH = "dialogue/chapter1.json";
constexpr int CONVERSATION_COUNT = 6;

} // namespace

NPC01Theo::NPC01Theo(Room &room, const Vec2 &position)
    : room(room), position(position) {
  this->getTransform().setPosition(position);
}

void NPC01Theo::spawn(Room &room, const EntityData &data) {
  if (data.getString("npc") != "theo_01_campfire")
    return;

  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  NPC01Theo &npc = room.spawn<NPC01Theo>(room, position);
  npc.setOrder(room.getRenderOrder() + 3000);
}

void NPC01Theo::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  TextureAtlas *atlas =
      scene->getAssets().load<TextureAtlas>(THEO_ATLAS);
  if (atlas == nullptr)
    return;

  for (int i = 0; i < 10; ++i) {
    const Subtexture *frame =
        atlas->get(std::string("characters/theo/theo") +
                   (i < 10 ? "0" : "") + std::to_string(i));
    if (frame != nullptr)
      this->frames.push_back(*frame);
  }
}

script::Task NPC01Theo::talk(Player &player) {
  Dialogue *dialogue = this->getScene()->getService<Dialogue>();
  if (dialogue == nullptr)
    co_return;

  player.setFrozen(true);
  const std::string key =
      "CH1_THEO_" + std::string(1, static_cast<char>('A' + this->conversation));
  co_await dialogue->say(DIALOGUE_PATH, key);
  player.getInput().setJumpPressed(false);
  player.getInput().setDashPressed(false);
  player.consumeJumpBuffer();
  player.consumeDashBuffer();
  player.setFrozen(false);

  this->conversation++;
  if (this->conversation >= CONVERSATION_COUNT)
    this->finished = true;
}

void NPC01Theo::update(float dt) {
  this->time += dt;
  if (!this->task.isDone()) {
    Scene *scene = this->getScene();
    Player *player = scene != nullptr ? scene->findFirst<Player>() : nullptr;
    this->wasUp = player != nullptr && player->getInput().getUp();
    return;
  }

  if (this->talking) {
    this->talking = false;
    Scene *scene = this->getScene();
    Player *player = scene != nullptr ? scene->findFirst<Player>() : nullptr;
    this->wasUp = player != nullptr && player->getInput().getUp();
    return;
  }

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Player *player = scene->findFirst<Player>();
  if (player == nullptr || player->isDead())
    return;

  const bool up = player->getInput().getUp();
  const bool upPressed = up && !this->wasUp;
  this->wasUp = up;
  if (this->talking || this->finished || !upPressed)
    return;

  const AABB2D bounds = player->getBody()->getBounds();
  const bool near =
      bounds.max.getX() > this->position.getX() - 8.0f &&
      bounds.min.getX() < this->position.getX() + 80.0f &&
      bounds.max.getY() > this->position.getY() - 8.0f &&
      bounds.min.getY() < this->position.getY();
  if (!near)
    return;

  this->talking = true;
  this->task = this->startTask(this->talk(*player));
}

void NPC01Theo::draw(Canvas2D &canvas) {
  if (this->frames.empty())
    return;

  const Subtexture &frame =
      this->frames[static_cast<std::size_t>(this->time * 10.0f) %
                   this->frames.size()];
  const float sourceWidth = frame.getSourceWidth();
  const float sourceHeight = frame.getSourceHeight();
  canvas.draw(frame,
              this->position.getX() - sourceWidth * 0.5f,
              this->position.getY() - sourceHeight, Color::WHITE,
              static_cast<int>(GameDepth::NPC));
}

} // namespace celeste::game

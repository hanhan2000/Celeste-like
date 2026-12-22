#include "game/entity/decorator/memorial.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/dialogue/dialogue.h"
#include "game/entity/player.h"
#include "game/map/room.h"

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *MEMORIAL_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *DIALOGUE_PATH = "dialogue/chapter1.json";

} // namespace

Memorial::Memorial(Room &room, const Vec2 &position)
    : room(room), position(position) {
  this->getTransform().setPosition(position);
}

void Memorial::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  Memorial &memorial = room.spawn<Memorial>(room, position);
  memorial.setOrder(room.getRenderOrder() + 3000);
}

void Memorial::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  TextureAtlas *atlas =
      scene->getAssets().load<TextureAtlas>(MEMORIAL_ATLAS);
  if (atlas == nullptr)
    return;

  if (const Subtexture *frame = atlas->get("scenery/memorial/memorial"))
    this->frame = *frame;
}

script::Task Memorial::showText() {
  Dialogue *dialogue = this->getScene()->getService<Dialogue>();
  if (dialogue == nullptr)
    co_return;

  co_await dialogue->say(DIALOGUE_PATH, "MEMORIAL");
}

void Memorial::update(float dt) {
  if (!this->task.isDone()) {
    this->task.update(dt);
    return;
  }

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Player *player = scene->findFirst<Player>();
  if (player == nullptr || player->isDead()) {
    this->wasInside = false;
    return;
  }

  const AABB2D bounds = player->getBody()->getBounds();
  const bool inside =
      bounds.max.getX() > this->position.getX() - 30.0f &&
      bounds.min.getX() < this->position.getX() + 30.0f &&
      bounds.max.getY() > this->position.getY() - 60.0f &&
      bounds.min.getY() < this->position.getY();
  if (inside && !this->wasInside)
    this->task = this->showText();
  this->wasInside = inside;
}

void Memorial::draw(Canvas2D &canvas) {
  if (this->frame.isEmpty())
    return;

  const float sourceWidth = this->frame.getSourceWidth();
  const float sourceHeight = this->frame.getSourceHeight();
  canvas.draw(this->frame,
              this->position.getX() - sourceWidth * 0.5f,
              this->position.getY() - sourceHeight, Color::WHITE, 100);
}

} // namespace celeste::game

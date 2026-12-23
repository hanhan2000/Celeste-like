#include "game/entity/checkpoint.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/event/checkpoint_activated.h"
#include "game/map/room.h"
#include "game/render/depth.h"

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;
using namespace celeste::scene;

Checkpoint::Checkpoint(const Vec2 &position, const TextureAtlas &atlas) {
  this->getTransform().setPosition(position);

  const Subtexture *source = atlas.get("objects/checkpoint/highlight00");
  if (source != nullptr)
    this->frame = *source;
}

void Checkpoint::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  TextureAtlas *atlas = room.getScene().getAssets().load<TextureAtlas>(
      "atlases/Gameplay0/index.json");
  if (atlas == nullptr)
    return;

  Checkpoint &checkpoint = room.spawn<Checkpoint>(position, *atlas);
  checkpoint.setOrder(room.getRenderOrder() + 4000);
}

void Checkpoint::onRoomActivated(const std::string &room) {
  if (this->triggered)
    return;
  this->triggered = true;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  event::EventManager *events = scene->getService<event::EventManager>();
  if (events == nullptr)
    return;

  events->emit(CheckpointActivatedEvent(room));
}

void Checkpoint::onRoomActivate(Room &room) {
  this->onRoomActivated(room.getAsset().getName());
}

void Checkpoint::draw(Canvas2D &canvas) {
  if (this->frame.isEmpty())
    return;

  canvas.draw(this->frame,
              this->getX() - this->frame.getSourceWidth() * 0.5f,
              this->getY() - this->frame.getSourceHeight(), Color::WHITE,
              static_cast<int>(GameDepth::Lamp));
}

} // namespace celeste::game

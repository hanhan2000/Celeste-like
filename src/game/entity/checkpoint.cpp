#include "game/entity/checkpoint.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/map/level.h"
#include "game/render/depth.h"
#include "game/save/save_manager.h"

#include <cstdio>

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

void Checkpoint::spawn(Level &level, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(level.getAsset().getX()) + data.x,
      static_cast<float>(level.getAsset().getY()) + data.y};

  TextureAtlas *atlas = level.getScene().getAssets().load<TextureAtlas>(
      "atlases/Gameplay0/index.json");
  if (atlas == nullptr)
    return;

  Checkpoint &checkpoint = level.spawn<Checkpoint>(position, *atlas);
  checkpoint.setOrder(level.getRenderOrder() + 4000);
}

void Checkpoint::onRoomActivated(const std::string &room) {
  if (this->triggered)
    return;
  this->triggered = true;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  SaveManager *saves = scene->getService<SaveManager>();
  if (saves == nullptr || !saves->isActive())
    return;

  if (!saves->reachCheckpoint(room))
    std::fprintf(stderr, "保存检查点失败\n");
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

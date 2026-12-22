#include "game/entity/decorator/lamp.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/map/room.h"
#include "game/render/depth.h"

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;

Lamp::Lamp(const Vec2 &position, bool broken, const TextureAtlas &atlas) {
  this->getTransform().setPosition(position);

  const Subtexture *source = atlas.get("scenery/lamp");
  if (source == nullptr)
    return;

  // 图集把普通灯和损坏灯打包在同一个 32x80 源帧的左右两半中
  const float sourceWidth = source->getSourceWidth() * 0.5f;
  const float sourceHeight = source->getSourceHeight();
  const float width = source->getWidth() * 0.5f;
  const float height = source->getHeight();

  this->frame =
      Subtexture(source->getTexture(), sourceWidth, sourceHeight, width, height,
                 source->getX() + (broken ? width : 0.0f), source->getY());
  this->frame.setOffsetX(broken ? 0.0f : source->getOffsetX());
  this->frame.setOffsetY(source->getOffsetY());
}

void Lamp::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  TextureAtlas *atlas = room.getScene().getAssets().load<TextureAtlas>(
      "atlases/Gameplay0/index.json");
  if (atlas == nullptr)
    return;

  Lamp &lamp = room.spawn<Lamp>(position, data.getBool("broken"), *atlas);
  lamp.setOrder(room.getRenderOrder() + 1);
}

void Lamp::draw(Canvas2D &canvas) {
  if (this->frame.isEmpty())
    return;

  const int depth = static_cast<int>(GameDepth::Lamp);
  canvas.draw(this->frame,
              this->getX() - this->frame.getSourceWidth() * 0.5f,
              this->getY() - this->frame.getSourceHeight(), Color::WHITE,
              depth);
}

} // namespace celeste::game

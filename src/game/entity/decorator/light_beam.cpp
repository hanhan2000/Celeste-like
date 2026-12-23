#include "game/entity/decorator/light_beam.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/player/player.h"
#include "game/map/room.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *LIGHT_ATLAS = "atlases/Gameplay0/index.json";
constexpr float DEG_TO_RAD = 0.017453292f;

} // namespace

LightBeam::LightBeam(const Vec2 &position, int lightWidth, int lightLength,
                     float rotation, std::string flag)
    : position(position), lightWidth(lightWidth), lightLength(lightLength),
      rotation(rotation * DEG_TO_RAD), flag(std::move(flag)) {
  this->getTransform().setPosition(position);
}

void LightBeam::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  LightBeam &beam = room.spawn<LightBeam>(
      position, static_cast<int>(data.width), static_cast<int>(data.height),
      data.getFloat("rotation"), data.getString("flag"));
  beam.setOrder(room.getRenderOrder() + 3000);
}

void LightBeam::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  TextureAtlas *atlas =
      scene->getAssets().load<TextureAtlas>(LIGHT_ATLAS);
  if (atlas == nullptr)
    return;

  const Subtexture *frame = atlas->get("util/lightbeam");
  if (frame == nullptr)
    return;

  this->beam = Subtexture(
      frame->getTexture(), frame->getSourceWidth(), frame->getSourceHeight(),
      static_cast<float>(this->lightLength), static_cast<float>(this->lightWidth),
      frame->getX(), frame->getY());
}

void LightBeam::update(float dt) {
  this->timer += dt;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Player *player = scene->findFirst<Player>();
  const bool active =
      player != nullptr && !player->isDead() && this->flag.empty();
  const float target = active ? 1.0f : 0.0f;
  this->alpha += std::clamp(target - this->alpha, -4.0f * dt, 4.0f * dt);
}

void LightBeam::draw(Canvas2D &canvas) {
  if (this->alpha <= 0.001f || this->beam.isEmpty())
    return;

  const float angle = this->rotation + 1.5707963f;
  const Vec2 direction{std::cos(angle), std::sin(angle)};
  const Vec2 center =
      this->position + direction * (static_cast<float>(this->lightLength) * 0.5f);
  const Color color =
      Color{0.8f, 1.0f, 1.0f, 0.4f * this->alpha};
  canvas.drawRotated(this->beam, center.getX(), center.getY(), angle, color,
                     -9998);
}

} // namespace celeste::game

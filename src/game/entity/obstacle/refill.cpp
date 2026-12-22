#include "game/entity/obstacle/refill.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/player.h"
#include "game/map/room.h"
#include "game/render/depth.h"

#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;

namespace {

constexpr const char *REFILL_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *REFILL_TOUCH_SOUND =
    "audio/sfx/general/diamond_touch.ogg";
constexpr const char *REFILL_RETURN_SOUND =
    "audio/sfx/general/diamond_return.ogg";
constexpr float REFILL_RESPAWN_SECONDS = 2.5f;

} // namespace

Refill::Refill(const Vec2 &position, bool twoDashes, bool oneUse,
               const TextureAtlas &atlas)
    : position(position), twoDashes(twoDashes), oneUse(oneUse) {
  this->getTransform().setPosition(position);

  const std::string prefix =
      twoDashes ? "objects/refillTwo/idle" : "objects/refill/idle";
  for (int i = 0; i < (twoDashes ? 12 : 5); ++i) {
    const Subtexture *frame =
        atlas.get(prefix + (i < 10 ? "0" : "") + std::to_string(i));
    if (frame != nullptr)
      this->frames.push_back(*frame);
  }
}

void Refill::spawn(Room &room, const EntityData &data) {
  TextureAtlas *atlas =
      room.getScene().getAssets().load<TextureAtlas>(REFILL_ATLAS);
  if (atlas == nullptr)
    return;

  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  Refill &refill =
      room.spawn<Refill>(position, data.getBool("twoDash"),
                          data.getBool("oneUse"), *atlas);
  refill.setOrder(room.getRenderOrder() + 9000);
}

bool Refill::hits(const Player &player) const {
  const AABB2D bounds = player.getBody()->getBounds();
  return bounds.min.getX() < this->position.getX() + 8.0f &&
         bounds.max.getX() > this->position.getX() - 8.0f &&
         bounds.min.getY() < this->position.getY() + 8.0f &&
         bounds.max.getY() > this->position.getY() - 8.0f;
}

void Refill::checkTrigger(Player &player) {
  if (this->hidden || player.isDead() || !this->hits(player))
    return;

  if (!player.useRefill(this->twoDashes))
    return;

  this->hidden = true;
  this->respawnTimer = REFILL_RESPAWN_SECONDS;
  if (this->getScene() != nullptr)
    playSfx(*this->getScene(), REFILL_TOUCH_SOUND);
}

void Refill::update(float dt) {
  this->time += dt;
  if (!this->hidden || this->oneUse)
    return;

  this->respawnTimer -= dt;
  if (this->respawnTimer > 0.0f)
    return;

  this->hidden = false;
  if (this->getScene() != nullptr)
    playSfx(*this->getScene(), REFILL_RETURN_SOUND);
}

void Refill::draw(Canvas2D &canvas) {
  if (this->hidden || this->frames.empty())
    return;

  const Subtexture &frame =
      this->frames[static_cast<std::size_t>(this->time * 10.0f) %
                   this->frames.size()];
  const float sourceWidth = frame.getSourceWidth();
  const float sourceHeight = frame.getSourceHeight();
  const float bob = std::sin(this->time * 3.0f) * 2.0f;
  canvas.draw(frame,
              this->position.getX() - sourceWidth * 0.5f,
              this->position.getY() + bob - sourceHeight * 0.5f,
              Color::WHITE, static_cast<int>(GameDepth::Lamp) - 100);
}

} // namespace celeste::game

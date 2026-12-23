#include "game/entity/obstacle/spring.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/player/player.h"
#include "game/map/room.h"
#include "game/render/depth.h"

#include <algorithm>
#include <array>
#include <string>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;

namespace {

constexpr const char *SPRING_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *SPRING_SOUND = "audio/sfx/general/spring.ogg";
constexpr float SPRING_WIDTH = 16.0f;
constexpr float SPRING_HEIGHT = 6.0f;
constexpr float SPRING_BOUNCE_FRAME_TIME = 0.07f;
constexpr std::array<std::size_t, 14> SPRING_BOUNCE_FRAMES{
    0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 4, 5};

} // namespace

Spring::Spring(const Vec2 &position, bool playerCanUse,
               const TextureAtlas &atlas)
    : position(position), playerCanUse(playerCanUse) {
  this->getTransform().setPosition(position);

  for (int i = 0; i < 6; ++i) {
    const std::string name =
        std::string("objects/spring/0") + static_cast<char>('0' + i);
    const Subtexture *frame = atlas.get(name);
    if (frame != nullptr)
      this->frames.push_back(*frame);
  }
}

void Spring::spawn(Room &room, const EntityData &data) {
  TextureAtlas *atlas =
      room.getScene().getAssets().load<TextureAtlas>(SPRING_ATLAS);
  if (atlas == nullptr)
    return;

  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  Spring &spring =
      room.spawn<Spring>(position, data.getBool("playerCanUse", true),
                          *atlas);
  spring.setOrder(room.getRenderOrder() + 9000);
}

bool Spring::hits(const Player &player) const {
  const AABB2D bounds = player.getBody()->getBounds();
  const float left = this->position.getX() - SPRING_WIDTH * 0.5f;
  const float right = left + SPRING_WIDTH;
  const float bottom = this->position.getY();
  const float top = bottom - SPRING_HEIGHT;

  return bounds.min.getX() < right && bounds.max.getX() > left &&
         bounds.min.getY() < bottom && bounds.max.getY() > top;
}

void Spring::checkTrigger(Player &player) {
  if (!this->playerCanUse || player.isDead() || !this->hits(player))
    return;

  if (player.getController().getVelocity().getY() < 0.0f)
    return;

  player.superBounce(this->position.getY() - SPRING_HEIGHT);
  this->bounceTimer = 0.0f;

  if (this->getScene() != nullptr)
    playSfx(*this->getScene(), SPRING_SOUND);
}

void Spring::update(float dt) {
  if (this->bounceTimer < 0.0f)
    return;

  this->bounceTimer += dt;
  if (this->bounceTimer >=
      SPRING_BOUNCE_FRAME_TIME *
          static_cast<float>(SPRING_BOUNCE_FRAMES.size()))
    this->bounceTimer = -1.0f;
}

void Spring::draw(Canvas2D &canvas) {
  if (this->frames.empty())
    return;

  std::size_t frameIndex = 0;
  if (this->bounceTimer >= 0.0f) {
    const std::size_t step = std::min(
        SPRING_BOUNCE_FRAMES.size() - 1,
        static_cast<std::size_t>(this->bounceTimer /
                                 SPRING_BOUNCE_FRAME_TIME));
    frameIndex = std::min<std::size_t>(SPRING_BOUNCE_FRAMES[step],
                                       this->frames.size() - 1);
  }

  const Subtexture &frame = this->frames[frameIndex];
  const float sourceWidth = frame.getSourceWidth();
  const float sourceHeight = frame.getSourceHeight();
  canvas.draw(frame,
              this->position.getX() - sourceWidth * 0.5f,
              this->position.getY() - sourceHeight, Color::WHITE,
              static_cast<int>(GameDepth::WireAbove) - 1);
}

} // namespace celeste::game

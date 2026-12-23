#include "game/entity/collectible/heart_gem.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/player/player.h"
#include "game/event/crystal_heart_collected.h"
#include "game/render/depth.h"

#include <cmath>
#include <string>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *HEART_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *HEART_SOUND =
    "audio/sfx/general/crystalheart_get.ogg";

} // namespace

HeartGem::HeartGem(const Vec2 &position, const TextureAtlas &atlas)
    : position(position) {
  this->getTransform().setPosition(position);

  for (int i = 0; i < 14; ++i) {
    const Subtexture *frame =
        atlas.get(std::string("collectables/heartGem/0/") +
                  (i < 10 ? "0" : "") + std::to_string(i));
    if (frame != nullptr)
      this->frames.push_back(*frame);
  }
}

bool HeartGem::overlaps(const Player &player) const {
  const AABB2D bounds = player.getBody()->getBounds();
  return bounds.min.getX() < this->position.getX() + 8.0f &&
         bounds.max.getX() > this->position.getX() - 8.0f &&
         bounds.min.getY() < this->position.getY() + 8.0f &&
         bounds.max.getY() > this->position.getY() - 8.0f;
}

void HeartGem::update(float dt) {
  if (this->collected)
    return;

  this->time += dt;
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Player *player = scene->findFirst<Player>();
  if (player == nullptr || player->isDead() || !this->overlaps(*player))
    return;

  this->collected = true;
  playSfx(*scene, HEART_SOUND);
  event::EventManager *events = scene->getService<event::EventManager>();
  if (events != nullptr)
    events->emit(CrystalHeartCollectedEvent());
}

void HeartGem::draw(Canvas2D &canvas) {
  if (this->collected || this->frames.empty())
    return;

  const Subtexture &frame =
      this->frames[static_cast<std::size_t>(this->time * 14.0f) %
                   this->frames.size()];
  const float bob = std::sin(this->time * 2.0f) * 2.0f;
  canvas.draw(frame,
              this->position.getX() - frame.getSourceWidth() * 0.5f,
              this->position.getY() + bob - frame.getSourceHeight() * 0.5f,
              Color::WHITE, static_cast<int>(GameDepth::Player) - 1);
}

} // namespace celeste::game

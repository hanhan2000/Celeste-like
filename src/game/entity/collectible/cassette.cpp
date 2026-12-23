#include "game/entity/collectible/cassette.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/player/player.h"
#include "game/event/cassette_collected.h"
#include "game/map/room.h"
#include "game/render/depth.h"
#include "game/save/save.h"
#include "game/save/save_manager.h"
#include "game/save/save_progress.h"

#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *CASSETTE_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *CASSETTE_SOUND =
    "audio/sfx/general/cassette_get.ogg";

} // namespace

Cassette::Cassette(const Vec2 &position, const TextureAtlas &atlas)
    : position(position) {
  this->getTransform().setPosition(position);
  for (int i = 0; i < 19; ++i) {
    const Subtexture *frame =
        atlas.get(std::string("collectables/cassette/idle") +
                  (i < 10 ? "0" : "") + std::to_string(i));
    if (frame != nullptr)
      this->frames.push_back(*frame);
  }
}

void Cassette::spawn(Room &room, const EntityData &data) {
  TextureAtlas *atlas =
      room.getScene().getAssets().load<TextureAtlas>(CASSETTE_ATLAS);
  if (atlas == nullptr)
    return;

  SaveManager *saves = room.getScene().getService<SaveManager>();
  Save *save = saves != nullptr ? saves->getActive() : nullptr;
  if (save != nullptr && save->getProgress().hasCassette())
    return;

  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  Cassette &cassette = room.spawn<Cassette>(position, *atlas);
  cassette.setOrder(room.getRenderOrder() + 8000);
}

bool Cassette::overlaps(const Player &player) const {
  const AABB2D bounds = player.getBody()->getBounds();
  return bounds.min.getX() < this->position.getX() + 10.0f &&
         bounds.max.getX() > this->position.getX() - 10.0f &&
         bounds.min.getY() < this->position.getY() + 10.0f &&
         bounds.max.getY() > this->position.getY() - 10.0f;
}

void Cassette::update(float dt) {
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
  playSfx(*scene, CASSETTE_SOUND);
  event::EventManager *events = scene->getService<event::EventManager>();
  if (events != nullptr)
    events->emit(CassetteCollectedEvent());
}

void Cassette::draw(Canvas2D &canvas) {
  if (this->collected || this->frames.empty())
    return;

  const Subtexture &frame =
      this->frames[static_cast<std::size_t>(this->time * 10.0f) %
                   this->frames.size()];
  const float sourceWidth = frame.getSourceWidth();
  const float sourceHeight = frame.getSourceHeight();
  canvas.draw(frame,
              this->position.getX() - sourceWidth * 0.5f,
              this->position.getY() - sourceHeight * 0.5f, Color::WHITE,
              static_cast<int>(GameDepth::Player) + 1);
}

} // namespace celeste::game

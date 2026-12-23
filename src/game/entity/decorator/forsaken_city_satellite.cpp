#include "game/entity/decorator/forsaken_city_satellite.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/collectible/heart_gem.h"
#include "game/entity/player/player.h"
#include "game/event/player_dash.h"
#include "game/event/set_session_flag_requested.h"
#include "game/map/room.h"
#include "game/save/save.h"
#include "game/save/save_manager.h"
#include "game/save/save_progress.h"

#include <cmath>
#include <string>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *SATELLITE_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *UNLOCKED_FLAG = "unlocked_satellite";

constexpr const char *CODE[] = {"U", "L", "DR", "UR", "L", "UL"};
constexpr int CODE_LENGTH = 6;
constexpr std::uint32_t CODE_COLORS[] = {0xf0f0f0, 0x9171f2, 0x0a44e0,
                                        0xb32d00, 0x9171f2, 0xffcd37};

std::string inputCode(const Vec2 &direction) {
  std::string code;
  if (direction.getY() < 0.0f)
    code += "U";
  else if (direction.getY() > 0.0f)
    code += "D";
  if (direction.getX() < 0.0f)
    code += "L";
  else if (direction.getX() > 0.0f)
    code += "R";
  return code;
}

} // namespace

ForsakenCitySatellite::ForsakenCitySatellite(
    Room &room, const Vec2 &position, const Vec2 &gemSpawnPosition,
    const TextureAtlas &atlas)
    : room(room), position(position), gemSpawnPosition(gemSpawnPosition) {
  this->getTransform().setPosition(position);
  if (const Subtexture *frame = atlas.get("objects/citysatellite/dish"))
    this->dish = *frame;
}

ForsakenCitySatellite::~ForsakenCitySatellite() { this->subscriptions.clear(); }

void ForsakenCitySatellite::spawn(Room &room, const EntityData &data) {
  if (data.name != "birdForsakenCityGem" || data.nodes.size() < 2)
    return;

  SaveManager *saves = room.getScene().getService<SaveManager>();
  Save *save = saves != nullptr ? saves->getActive() : nullptr;
  if (save != nullptr && save->getProgress().hasCrystalHeart())
    return;

  TextureAtlas *atlas =
      room.getScene().getAssets().load<TextureAtlas>(SATELLITE_ATLAS);
  if (atlas == nullptr)
    return;

  const Vec2 offset{static_cast<float>(room.getAsset().getX()),
                    static_cast<float>(room.getAsset().getY())};
  const Vec2 position = offset + Vec2{data.x, data.y};
  const Vec2 gemSpawn = offset + Vec2{data.nodes[1].x, data.nodes[1].y};

  ForsakenCitySatellite &satellite =
      room.spawn<ForsakenCitySatellite>(room, position, gemSpawn, *atlas);
  satellite.setOrder(room.getRenderOrder() + 3000);

  if (save != nullptr && save->getProgress().hasFlag(UNLOCKED_FLAG)) {
    room.spawn<HeartGem>(gemSpawn, *atlas);
    satellite.solved = true;
  }
}

void ForsakenCitySatellite::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  event::EventManager *events = scene->getService<event::EventManager>();
  if (events == nullptr)
    return;

  this->subscriptions.push_back(events->subscribe<PlayerDashEvent>(
      [this](const PlayerDashEvent &event) { this->onDash(event); }));
}

void ForsakenCitySatellite::onDash(const PlayerDashEvent &event) {
  if (this->solved)
    return;

  Player *player = this->room.getScene().findFirst<Player>();
  if (player == nullptr)
    return;
  const LevelAsset &asset = this->room.getAsset();
  const AABB2D bounds = player->getBody()->getBounds();
  if (bounds.max.getX() <= static_cast<float>(asset.getX()) ||
      bounds.min.getX() >=
          static_cast<float>(asset.getX() + asset.getWidth()) ||
      bounds.max.getY() <= static_cast<float>(asset.getY()) ||
      bounds.min.getY() >=
          static_cast<float>(asset.getY() + asset.getHeight()))
    return;

  const std::string code = inputCode(event.getDirection());
  if (code.empty())
    return;

  this->recentInputs.push_back(code);
  if (this->recentInputs.size() > CODE_LENGTH)
    this->recentInputs.erase(this->recentInputs.begin());
  if (this->recentInputs.size() < CODE_LENGTH)
    return;

  for (int i = 0; i < CODE_LENGTH; ++i)
    if (this->recentInputs[i] != CODE[i])
      return;

  this->solve();
}

void ForsakenCitySatellite::solve() {
  if (this->solved)
    return;
  this->solved = true;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  event::EventManager *events = scene->getService<event::EventManager>();
  if (events != nullptr)
    events->emit(SetSessionFlagRequestedEvent(UNLOCKED_FLAG));

  TextureAtlas *atlas =
      scene->getAssets().load<TextureAtlas>(SATELLITE_ATLAS);
  if (atlas != nullptr)
    this->room.spawn<HeartGem>(this->gemSpawnPosition, *atlas);

  playSfx(*scene, "audio/sfx/general/crystalheart_get.ogg");
}

void ForsakenCitySatellite::update(float) {}

void ForsakenCitySatellite::draw(Canvas2D &canvas) {
  const int depth = 8999;
  if (!this->dish.isEmpty())
    canvas.draw(this->dish,
                this->position.getX() - this->dish.getSourceWidth() * 0.5f,
                this->position.getY() - this->dish.getSourceHeight(),
                Color::WHITE,
                depth);

  if (this->solved)
    return;

  for (int i = 0; i < CODE_LENGTH; ++i)
    canvas.drawRect(
        this->position.getX() - 25.0f + static_cast<float>(i) * 9.0f,
        this->position.getY() - 92.0f, 6.0f, 6.0f,
        Color::fromHex(CODE_COLORS[i]), depth);
}

} // namespace celeste::game

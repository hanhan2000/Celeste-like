#include "game/scene/scene.h"

#include "engine/asset/asset.h"
#include "engine/engine.h"
#include "engine/event/entity_land.h"
#include "engine/event/event_manager.h"
#include "engine/input/controller.h"
#include "engine/particle/particle_manager.h"
#include "engine/physics/physics.h"
#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/map/level.h"
#include "game/map/map.h"
#include "game/particle/particle_presets.h"
#include "game/particle/sprite_particle.h"
#include "game/render/depth.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <numbers>
#include <random>

namespace {

constexpr float LAND_DUST_MIN_SPEED = 80.0f;
constexpr int LAND_DUST_COUNT = 8;
constexpr float LAND_DUST_SPREAD = 4.0f;

} // namespace

GameScene::GameScene() {
  this->addService<TextureAtlas>("atlases/Gameplay0/index.json");
  this->addService<ParticlePresets>();
  this->addService<EventManager>();
  this->addService<Physics2D>();
  this->addService<ParticleManager>();
}

GameScene::~GameScene() {
  this->levelTransition.reset();
  this->map.reset();
  this->clearEntities();
}

void GameScene::open() {
  AssetManager *assets = this->getService<AssetManager>();
  InputController *input = this->getService<InputController>();
  ParticleManager *particles = this->getService<ParticleManager>();
  TextureAtlas *atlas = this->getService<TextureAtlas>();
  EventManager *events = this->getService<EventManager>();

  if (assets == nullptr || input == nullptr || particles == nullptr ||
      atlas == nullptr || events == nullptr ||
      this->getService<Physics2D>() == nullptr ||
      this->getService<ParticlePresets>() == nullptr)
    return;

  particles->clear();

  events->subscribe<EntityLandEvent>(
      [this](const EntityLandEvent &event) { this->onEntityLand(event); });

  MapAsset *mapAsset = assets->get<MapAsset>("map/0-Intro.bin");
  if (mapAsset == nullptr)
    return;

  if (!this->backdropPainter.load(mapAsset->getStyleBackgrounds(),
                                  mapAsset->getStyleForegrounds(), *atlas))
    std::fprintf(stderr, "BackdropPainter 加载失败\n");

  this->map = std::make_unique<Map>(*mapAsset, *this);

  const Level &level = this->map->getCurrentLevel();
  const LevelAsset &asset = level.getAsset();

  this->camera.setViewSize(320.0f, 180.0f);
  this->camera.setBounds(
      static_cast<float>(asset.getX()), static_cast<float>(asset.getY()),
      static_cast<float>(asset.getWidth()), level.getCameraBoundsHeight());
  this->camera.snapTo(this->map->getPlayer().getFoot(),
                      level.getCameraOffset());

  this->levelTransition =
      std::make_unique<LevelTransition>(*this->map, this->camera);

  this->map->getPlayer().bind(*input);
}

void GameScene::onEntityLand(const EntityLandEvent &event) {
  if (event.getSpeed() < LAND_DUST_MIN_SPEED)
    return;

  ParticleManager *particles = this->getService<ParticleManager>();
  ParticlePresets *presets = this->getService<ParticlePresets>();
  if (particles == nullptr || presets == nullptr)
    return;

  const Vec2 &foot = event.getFoot();
  const float direction = -std::numbers::pi_v<float> * 0.5f;
  std::uniform_real_distribution<float> spread(-LAND_DUST_SPREAD,
                                               LAND_DUST_SPREAD);

  for (int i = 0; i < LAND_DUST_COUNT; i++) {
    const Vec2 position{foot.getX() + spread(this->random), foot.getY()};

    particles->add(static_cast<int>(GameDepth::FrontParticles),
                   SpriteParticle::create(presets->getDust(), position,
                                          direction, this->random));
  }
}

void GameScene::update(double dt) {
  if (this->map == nullptr)
    return;

  ParticleManager *particles = this->getService<ParticleManager>();
  if (particles == nullptr)
    return;

  this->map->update(dt);
  particles->update(dt);
}

void GameScene::present(const RenderFrame &frame) {
  if (this->map == nullptr || this->levelTransition == nullptr)
    return;

  ParticleManager *particles = this->getService<ParticleManager>();
  if (particles == nullptr)
    return;

  this->map->present(frame.alpha);
  particles->present(frame.alpha);

  this->levelTransition->update();

  const Level &level = this->map->getCurrentLevel();

  this->camera.update(frame.frameDelta, this->map->getPlayer().getRenderFoot(),
                      level.getCameraOffset());
}

void GameScene::render(Paint &paint) {
  if (this->map == nullptr)
    return;

  ParticleManager *particles = this->getService<ParticleManager>();
  if (particles == nullptr)
    return;

  const Vec2 &cam = this->camera.getPosition();

  this->backdropPainter.draw(paint, this->camera);

  paint.push(-std::floor(cam.getX()), -std::floor(cam.getY()));

  particles->draw(paint);

  this->map->render(paint, cam, this->camera.getViewSize());

  paint.pop();
}

Map &GameScene::getMap() { return *this->map; }

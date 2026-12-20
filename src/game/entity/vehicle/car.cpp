#include "game/entity/vehicle/car.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/body2d.h"
#include "engine/physics/collider2d.h"
#include "engine/physics/world2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/decorator/pavement.h"
#include "game/map/level.h"
#include "game/physics_layers.h"
#include "game/render/depth.h"

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *ATLAS_PATH = "atlases/Gameplay0/index.json";

constexpr float CAR_PAVEMENT_GAP = 48.0f;

constexpr float ROOF_TOP = -17.0f;
constexpr float HOOD_TOP = -11.0f;

constexpr float BARRIER_FIRST_X = 32.0f;
constexpr float BARRIER_SECOND_X = 41.0f;

constexpr Color BARRIER_BACK_COLOR = Color::fromHex(0xA9A9A9);

} // namespace

Car::Car(const Vec2 &position, Level &level) : level(&level) {
  this->body->setMode(BodyMode::Kinematic);
  this->body->getFilter() = CollisionFilter{LayerObstacle, LayerPlayer};
  this->body->setPosition(position);

  auto &roof = this->body->addBoxColliderFromTopLeft(
      {25.0f, 4.0f}, {-15.0f, ROOF_TOP});
  roof.addInteraction(this->oneWay);

  auto &hood = this->body->addBoxColliderFromTopLeft(
      {19.0f, 4.0f}, {8.0f, HOOD_TOP});
  hood.addInteraction(this->oneWay);
}

void Car::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  TextureAtlas *atlas =
      scene->getAssets().load<TextureAtlas>(ATLAS_PATH);
  if (atlas == nullptr)
    return;

  if (const Subtexture *frame = atlas->get("scenery/car/body"))
    this->bodyFrame = *frame;

  if (const Subtexture *frame = atlas->get("scenery/car/wheels"))
    this->wheelsFrame = *frame;

  if (const Subtexture *frame = atlas->get("scenery/car/barrier"))
    this->barrierFrame = *frame;

  if (this->level == nullptr)
    return;

  const float left = static_cast<float>(this->level->getAsset().getX());
  const float width = this->getX() - left - CAR_PAVEMENT_GAP;
  if (width <= 0.0f)
    return;

  auto &pavement = scene->createEntity<Pavement>(
      Vec2{left, this->getY()}, width, *atlas);

  this->level->addDecorator(pavement);
}

void Car::activate(PhysicsWorld2D &world) {
  this->body->attach(world);
}

void Car::deactivate() {
  this->body->detach();
}

void Car::draw(Canvas2D &canvas) {
  if (!this->wheelsFrame.isEmpty())
    canvas.draw(this->wheelsFrame,
                this->getX() - this->wheelsFrame.getSourceWidth() * 0.5f,
                this->getY() - this->wheelsFrame.getSourceHeight(),
                Color::WHITE, static_cast<int>(GameDepth::CarWheels));

  if (!this->bodyFrame.isEmpty())
    canvas.draw(this->bodyFrame,
                this->getX() - this->bodyFrame.getSourceWidth() * 0.5f,
                this->getY() - this->bodyFrame.getSourceHeight(),
                Color::WHITE, static_cast<int>(GameDepth::CarBody));

  if (this->barrierFrame.isEmpty())
    return;

  const float barrierY = this->getY() - this->barrierFrame.getSourceHeight();

  canvas.draw(this->barrierFrame, this->getX() + BARRIER_FIRST_X, barrierY,
              Color::WHITE, static_cast<int>(GameDepth::CarBarrierFront));
  canvas.draw(this->barrierFrame, this->getX() + BARRIER_SECOND_X, barrierY,
              BARRIER_BACK_COLOR,
              static_cast<int>(GameDepth::CarBarrierBack));
}

} // namespace celeste::game

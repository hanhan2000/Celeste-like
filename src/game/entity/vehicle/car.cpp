#include "game/entity/vehicle/car.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/collider2d.h"
#include "engine/physics/world2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/decorator/pavement.h"
#include "game/entity/player.h"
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
constexpr float ONE_WAY_TOLERANCE = 0.01f;

constexpr float BARRIER_FIRST_X = 32.0f;
constexpr float BARRIER_SECOND_X = 41.0f;

constexpr Color BARRIER_BACK_COLOR = Color::fromHex(0xA9A9A9);

void setupBody(Body2D &body, const Vec2 &position) {
  body.setMode(BodyMode::Kinematic);
  body.getFilter() = CollisionFilter{LayerObstacle, LayerPlayer};
  body.setPosition(position);
}

} // namespace

Car::Car(const Vec2 &position, Level &level) : level(&level) {
  this->getTransform().setPosition(position);

  setupBody(this->roofBody, position);
  setupBody(this->hoodBody, position);

  this->roofCollider = &this->roofBody.addBoxColliderFromTopLeft(
      {25.0f, 4.0f}, {-15.0f, ROOF_TOP});
  this->hoodCollider = &this->hoodBody.addBoxColliderFromTopLeft(
      {19.0f, 4.0f}, {8.0f, HOOD_TOP});

  this->roofCollider->setSensor(true);
  this->hoodCollider->setSensor(true);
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
  this->roofCollider->setSensor(true);
  this->hoodCollider->setSensor(true);

  this->roofBody.attach(world);
  this->hoodBody.attach(world);
}

void Car::deactivate() {
  this->roofBody.detach();
  this->hoodBody.detach();
}

void Car::updateOneWay(const Player &player) {
  const float footY = player.getBody()->getBounds().max.getY();

  const auto playerAbove = [&](const Body2D &body, const Collider2D &collider) {
    const AABB2D bounds = collider.getShape()->computeAABB(
        collider.getWorldTransform(body.getTransform()));
    return footY <= bounds.min.getY() + ONE_WAY_TOLERANCE;
  };

  this->roofCollider->setSensor(
      !playerAbove(this->roofBody, *this->roofCollider));
  this->hoodCollider->setSensor(
      !playerAbove(this->hoodBody, *this->hoodCollider));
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

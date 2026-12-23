#include "game/entity/vehicle/car.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/body2d.h"
#include "engine/physics/collision2d.h"
#include "engine/physics/collider2d.h"
#include "engine/physics/queries.h"
#include "engine/physics/world2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/decorator/pavement.h"
#include "game/map/room.h"
#include "game/physics_layers.h"
#include "game/render/depth.h"

#include <algorithm>
#include <vector>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *ATLAS_PATH = "atlases/Gameplay0/index.json";

constexpr float CAR_PAVEMENT_GAP = 48.0f;

constexpr int CAR_RENDER_OFFSET = 2000;
constexpr int PAVEMENT_RENDER_OFFSET = 2;

constexpr float ROOF_TOP = -17.0f;
constexpr float HOOD_TOP = -11.0f;

constexpr float BARRIER_FIRST_X = 32.0f;
constexpr float BARRIER_SECOND_X = 41.0f;

constexpr Color BARRIER_BACK_COLOR = Color::fromHex(0xA9A9A9);

// 对应 Celeste IntroCar：踩上时下沉 2px，之后以 10px/s 回弹；
// 有人站立时停在 1px，离开后回到原位。
constexpr int CAR_DIP_PIXELS = 2;
constexpr int CAR_REST_DIP_PIXELS = 1;
constexpr float CAR_RECOVERY_SPEED = 10.0f;

// 原版 Actor.IsRiding 会把角色下移 1px 检测；这里等价为把车碰撞箱上移 1px。
constexpr float CAR_RIDER_PROBE_OFFSET = -1.0f;

// GJK 会把贴边判为 overlap，用极小穿透量还原原版的严格相交判断。
constexpr float CAR_OVERLAP_TOLERANCE = 0.001f;

void collectOverlaps(const Body2D &car, const PhysicsWorld2D &world,
                     float offsetY, const QueryFilter2D &filter,
                     std::vector<Body2D *> &out) {
  for (const Collider2D &collider : car.getColliders()) {
    const Shape2DPtr &shape = collider.getShape();
    if (shape == nullptr)
      continue;

    auto probe = collider.getWorldTransform(car.getTransform());
    probe.setPosition(probe.getPosition() + Vec2{0.0f, offsetY});

    for (const OverlapResult2D &hit : world.overlap(*shape, probe, filter)) {
      if (hit.body == nullptr || hit.collider == nullptr ||
          hit.collider->getShape() == nullptr)
        continue;

      const auto otherTransform =
          hit.collider->getWorldTransform(hit.body->getTransform());
      const auto manifold = collideConvex2D(
          *shape, probe, *hit.collider->getShape(), otherTransform);
      if (!manifold.has_value() ||
          manifold->penetration <= CAR_OVERLAP_TOLERANCE)
        continue;

      if (std::find(out.begin(), out.end(), hit.body) != out.end())
        continue;

      out.push_back(hit.body);
    }
  }
}

std::vector<Body2D *> findRiders(const Body2D &car,
                                 const PhysicsWorld2D &world) {
  QueryFilter2D filter;
  filter.mask = LayerPlayer;

  // 对应原版 CollideCheckOutside：当前没有与车重叠，但向下 1px 后会重叠。
  std::vector<Body2D *> currentOverlaps;
  collectOverlaps(car, world, 0.0f, filter, currentOverlaps);

  std::vector<Body2D *> riders;
  collectOverlaps(car, world, CAR_RIDER_PROBE_OFFSET, filter, riders);

  riders.erase(std::remove_if(riders.begin(), riders.end(),
                              [&currentOverlaps](Body2D *body) {
                                return std::find(currentOverlaps.begin(),
                                                 currentOverlaps.end(),
                                                 body) !=
                                       currentOverlaps.end();
                              }),
               riders.end());

  return riders;
}

} // namespace

Car::Car(const Vec2 &position) : anchor(position) {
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

void Car::spawn(Room &room, const EntityData &data) {
  const float roomLeft = static_cast<float>(room.getAsset().getX());
  const Vec2 position{roomLeft + data.x,
                      static_cast<float>(room.getAsset().getY()) + data.y};

  Car &car = room.spawn<Car>(position);
  car.setOrder(room.getRenderOrder() + CAR_RENDER_OFFSET);

  const float width = car.getX() - roomLeft - CAR_PAVEMENT_GAP;
  if (width <= 0.0f)
    return;

  TextureAtlas *atlas = room.getScene().getAssets().load<TextureAtlas>(
      ATLAS_PATH);
  if (atlas == nullptr)
    return;

  Pavement &pavement =
      room.spawn<Pavement>(Vec2{roomLeft, car.getY()}, width, *atlas);
  pavement.setOrder(room.getRenderOrder() + PAVEMENT_RENDER_OFFSET);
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
}

void Car::update(float dt) {
  if (this->world == nullptr)
    return;

  PhysicsWorld2D &world = *this->world;
  Body2D &body = *this->body;

  const std::vector<Body2D *> riders = findRiders(body, world);
  const bool hasRider = !riders.empty();

  const auto moveWithRiders = [&](float dy) {
    for (Body2D *rider : riders)
      rider->setPosition(rider->getPosition() + Vec2{0.0f, dy});

    body.setPosition(body.getPosition() + Vec2{0.0f, dy});
  };

  // 有人时只回弹到 1px，无人时回弹到原位。
  if (this->dipPixels > 0 &&
      (!hasRider || this->dipPixels > CAR_REST_DIP_PIXELS)) {
    this->recovery += CAR_RECOVERY_SPEED * dt;

    while (this->recovery >= 1.0f &&
           this->dipPixels > (hasRider ? CAR_REST_DIP_PIXELS : 0)) {
      this->recovery -= 1.0f;
      this->dipPixels--;
      moveWithRiders(-1.0f);
    }
  }

  // 车回到原位后第一次有人站上来，立即下沉。
  if (this->dipPixels <= 0 && !this->hadRider && hasRider) {
    this->dipPixels = CAR_DIP_PIXELS;
    moveWithRiders(static_cast<float>(CAR_DIP_PIXELS));
  }

  this->hadRider = hasRider;
}

void Car::activate(PhysicsWorld2D &world) {
  this->world = &world;
  this->body->setPosition(this->anchor);
  this->dipPixels = 0;
  this->recovery = 0.0f;
  this->hadRider = false;
  this->body->attach(world);
}

void Car::deactivate() {
  this->body->detach();
  this->world = nullptr;
}

void Car::onRoomActivate(Room &room) {
  this->activate(room.getScene().getPhysicsSpace().getWorld2D());
}

void Car::onRoomDeactivate() { this->deactivate(); }

void Car::draw(Canvas2D &canvas) {
  if (!this->wheelsFrame.isEmpty())
    canvas.draw(
        this->wheelsFrame,
        this->anchor.getX() - this->wheelsFrame.getSourceWidth() * 0.5f,
        this->anchor.getY() - this->wheelsFrame.getSourceHeight(),
        Color::WHITE, static_cast<int>(GameDepth::CarWheels));

  if (!this->bodyFrame.isEmpty())
    canvas.draw(this->bodyFrame,
                this->getX() - this->bodyFrame.getSourceWidth() * 0.5f,
                this->getY() - this->bodyFrame.getSourceHeight(),
                Color::WHITE, static_cast<int>(GameDepth::CarBody));

  if (this->barrierFrame.isEmpty())
    return;

  const float barrierY =
      this->anchor.getY() - this->barrierFrame.getSourceHeight();

  canvas.draw(this->barrierFrame, this->anchor.getX() + BARRIER_FIRST_X,
              barrierY, Color::WHITE,
              static_cast<int>(GameDepth::CarBarrierFront));
  canvas.draw(this->barrierFrame, this->anchor.getX() + BARRIER_SECOND_X,
              barrierY, BARRIER_BACK_COLOR,
              static_cast<int>(GameDepth::CarBarrierBack));
}

} // namespace celeste::game

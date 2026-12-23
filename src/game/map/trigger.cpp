#include "game/map/trigger.h"

#include "engine/event/event_manager.h"
#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_clip.h"
#include "engine/scene/scene.h"
#include "game/audio/sfx.h"
#include "game/entity/player/player.h"
#include "game/event/golden_berry_collected.h"
#include "game/event/map_event_triggered.h"
#include "game/map/room.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;

namespace {

float clampedMap(float value, float fromMin, float fromMax, float toMin,
                 float toMax) {
  if (fromMin == fromMax)
    return toMin;

  const float amount =
      std::clamp((value - fromMin) / (fromMax - fromMin), 0.0f, 1.0f);
  return toMin + (toMax - toMin) * amount;
}

Vec2 levelOffset(const Room &room) {
  const LevelAsset &asset = room.getAsset();
  return {static_cast<float>(asset.getX()), static_cast<float>(asset.getY())};
}

class CameraOffsetTrigger final : public Trigger {
public:
  CameraOffsetTrigger(Room &room, const TriggerData &data)
      : Trigger(room, data) {}

protected:
  void onEnter(Player &) override {
    const Vec2 offset{this->data.getFloat("cameraX") * 48.0f,
                      this->data.getFloat("cameraY") * 32.0f};
    this->room.setCameraOffset(offset);
  }
};

class CameraTargetTrigger final : public Trigger {
private:
  Vec2 target;
  float lerpStrength = 0.0f;
  std::string positionMode = "NoEffect";
  bool ignoreX = false;
  bool ignoreY = false;

public:
  CameraTargetTrigger(Room &room, const TriggerData &data)
      : Trigger(room, data) {
    if (!data.nodes.empty())
      this->target = levelOffset(room) +
                     Vec2{data.nodes.front().x, data.nodes.front().y};
    else
      this->target = this->position + Vec2{this->width * 0.5f,
                                           this->height * 0.5f};

    this->lerpStrength = data.getFloat("lerpStrength");
    this->positionMode = data.getString("positionMode", "NoEffect");
    this->ignoreX = data.getBool("yOnly");
    this->ignoreY = data.getBool("xOnly");
  }

protected:
  void onStay(Player &player) override {
    const float lerp =
        std::clamp(this->lerpStrength *
                       this->getPositionLerp(player, this->positionMode),
                   0.0f, 1.0f);
    player.setCameraAnchor(this->target, {lerp, lerp}, this->ignoreX,
                           this->ignoreY);
  }
};

class ChangeRespawnTrigger final : public Trigger {
private:
  Vec2 target;

public:
  ChangeRespawnTrigger(Room &room, const TriggerData &data)
      : Trigger(room, data) {
    if (!data.nodes.empty())
      this->target = levelOffset(room) +
                     Vec2{data.nodes.front().x, data.nodes.front().y};
    else
      this->target = this->position + Vec2{this->width * 0.5f,
                                           this->height * 0.5f};
  }

protected:
  void onEnter(Player &) override {
    const int solidX = static_cast<int>(std::floor(this->target.getX()));
    const int solidY =
        static_cast<int>(std::floor(this->target.getY() - 4.0f));
    if (this->room.isSolidAt(solidX, solidY))
      return;

    this->room.updateRespawnPoint(this->target);
  }
};

class EventTrigger final : public Trigger {
private:
  std::string eventName;
  bool triggered = false;

public:
  EventTrigger(Room &room, const TriggerData &data)
      : Trigger(room, data), eventName(data.getString("event")) {}

protected:
  void onEnter(Player &) override {
    if (this->triggered)
      return;
    this->triggered = true;

    event::EventManager *events =
        this->room.getScene().getService<event::EventManager>();
    if (events != nullptr)
      events->emit(MapEventTriggeredEvent(this->eventName));
  }
};

class GoldenBerryCollectTrigger final : public Trigger {
public:
  GoldenBerryCollectTrigger(Room &room, const TriggerData &data)
      : Trigger(room, data) {}

protected:
  void onEnter(Player &player) override {
    if (!player.hasGoldenBerry())
      return;

    player.setGoldenBerry(false);
    playSfx(this->room.getScene(),
            "audio/sfx/general/strawberry_gold.ogg");

    event::EventManager *events =
        this->room.getScene().getService<event::EventManager>();
    if (events != nullptr)
      events->emit(GoldenBerryCollectedEvent());
  }
};

} // namespace

Trigger::Trigger(Room &room, const TriggerData &data)
    : room(room), data(data) {
  const LevelAsset &asset = room.getAsset();
  this->position = {static_cast<float>(asset.getX()) + data.x,
                    static_cast<float>(asset.getY()) + data.y};
  this->width = data.width;
  this->height = data.height;
}

bool Trigger::overlaps(const Player &player) const {
  const AABB2D bounds = player.getBody()->getBounds();
  return bounds.min.getX() < this->position.getX() + this->width &&
         bounds.max.getX() > this->position.getX() &&
         bounds.min.getY() < this->position.getY() + this->height &&
         bounds.max.getY() > this->position.getY();
}

float Trigger::getPositionLerp(const Player &player,
                               const std::string &mode) const {
  const Vec2 center = player.getCenter();
  const float left = this->position.getX();
  const float top = this->position.getY();
  const float right = left + this->width;
  const float bottom = top + this->height;

  if (mode == "HorizontalCenter")
    return std::min(
        clampedMap(center.getX(), left, (left + right) * 0.5f, 0.0f, 1.0f),
        clampedMap(center.getX(), right, (left + right) * 0.5f, 0.0f, 1.0f));
  if (mode == "VerticalCenter")
    return std::min(
        clampedMap(center.getY(), top, (top + bottom) * 0.5f, 0.0f, 1.0f),
        clampedMap(center.getY(), bottom, (top + bottom) * 0.5f, 0.0f, 1.0f));
  if (mode == "TopToBottom")
    return clampedMap(center.getY(), top, bottom, 0.0f, 1.0f);
  if (mode == "BottomToTop")
    return clampedMap(center.getY(), bottom, top, 0.0f, 1.0f);
  if (mode == "LeftToRight")
    return clampedMap(center.getX(), left, right, 0.0f, 1.0f);
  if (mode == "RightToLeft")
    return clampedMap(center.getX(), right, left, 0.0f, 1.0f);

  return 1.0f;
}

void Trigger::update(Player &player) {
  const bool inside = this->overlaps(player);
  if (inside && !this->playerInside)
    this->onEnter(player);
  if (inside)
    this->onStay(player);
  else if (this->playerInside)
    this->onLeave(player);

  this->playerInside = inside;
}

std::unique_ptr<Trigger> createTrigger(Room &room,
                                       const TriggerData &data) {
  if (data.name == "cameraOffsetTrigger")
    return std::make_unique<CameraOffsetTrigger>(room, data);
  if (data.name == "cameraTargetTrigger")
    return std::make_unique<CameraTargetTrigger>(room, data);
  if (data.name == "changeRespawnTrigger")
    return std::make_unique<ChangeRespawnTrigger>(room, data);
  if (data.name == "eventTrigger")
    return std::make_unique<EventTrigger>(room, data);
  if (data.name == "goldenBerryCollectTrigger")
    return std::make_unique<GoldenBerryCollectTrigger>(room, data);

  return nullptr;
}

} // namespace celeste::game

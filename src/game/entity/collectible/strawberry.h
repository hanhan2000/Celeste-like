#pragma once

#include "engine/animation/wiggler.h"
#include "engine/event/event_manager.h"
#include "engine/render/texture.h"
#include "game/entity/decorator/decorator.h"
#include "game/render/lighting/bloom_source.h"
#include "game/render/lighting/light_source.h"

#include <random>
#include <vector>

namespace celeste::game {

class Room;
class Player;
class PlayerDashEvent;
struct EntityData;
class TextureAtlas;

class Strawberry : public Decorator, public LightEmitter, public BloomEmitter {
private:
  Room &room;
  math::Vec2 position;
  math::Vec2 startPosition;
  int entityId = -1;
  bool winged = false;
  bool wingsLost = false;
  bool golden = false;
  bool carryGolden = false;
  bool collected = false;
  bool following = false;
  bool flyingAway = false;
  bool wingsBurstDone = true;
  bool laughPlayed = false;
  bool flyawayPlayed = false;
  bool gone = false;
  float time = 0.0f;
  float collectTime = 0.0f;
  float flapSpeed = 0.0f;
  float pulseTimer = 0.0f;
  float idleStartTime = 0.0f;
  float wobbleTime = 0.0f;
  float followDelayTimer = 0.0f;
  float collectTimer = 0.0f;
  float flyTimer = 0.0f;
  float wingFreezeTimer = 0.0f;
  int lastFlapStep = 0;
  int lastPulseStep = -1;
  int wingFreezeStep = 0;

  std::mt19937 random;
  animation::Wiggler wiggler;
  animation::Wiggler rotateWiggler;

  std::vector<render::Subtexture> bodyFrames;
  std::vector<render::Subtexture> wingFrames;
  std::vector<event::EventManager::Subscription> subscriptions;

  bool overlaps(const Player &player) const;
  void touch(Player &player);
  void updateFollowing(float dt);
  void updateFlyingAway(float dt);
  void onDash(const PlayerDashEvent &event);
  void collect(Player &player);
  bool isCollectFinished() const;
  int flapStep() const;
  int animationStep() const;
  void updatePulse();
  void pulse();
  bool overlapsSolid() const;
  const render::Subtexture *wingFrame(int step) const;
  float bobOffset() const;
  const render::Subtexture *currentFrame() const;

public:
  Strawberry(Room &room, const math::Vec2 &position, int entityId,
             bool winged, bool golden, bool carryGolden,
             const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void onAttach() override;
  void onDetach() override;

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;

  bool getLight(LightSource &light) const override;
  bool getBloom(BloomSource &bloom) const override;

  bool isGolden() const { return this->golden; }
};

} // namespace celeste::game

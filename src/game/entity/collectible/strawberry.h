#pragma once

#include "engine/render/texture.h"
#include "game/entity/decorator/decorator.h"
#include "game/render/lighting/bloom_source.h"
#include "game/render/lighting/light_source.h"

#include <vector>

namespace celeste::game {

class Room;
class Player;
struct EntityData;
class TextureAtlas;

class Strawberry : public Decorator, public LightEmitter, public BloomEmitter {
private:
  Room &room;
  math::Vec2 position;
  math::Vec2 startPosition;
  int entityId = -1;
  bool winged = false;
  bool golden = false;
  bool carryGolden = false;
  bool collected = false;
  float time = 0.0f;
  float collectTime = 0.0f;
  float flapSpeed = 0.0f;
  float pulseTimer = 0.0f;
  int lastFlapStep = 0;
  int lastPulseStep = -1;

  std::vector<render::Subtexture> bodyFrames;
  std::vector<render::Subtexture> wingFrames;

  bool overlaps(const Player &player) const;
  void collect(Player &player);
  bool isCollectFinished() const;
  int flapStep() const;
  int animationStep() const;
  float bobOffset() const;
  const render::Subtexture *currentFrame() const;

public:
  Strawberry(Room &room, const math::Vec2 &position, int entityId,
             bool winged, bool golden, bool carryGolden,
             const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;

  bool getLight(LightSource &light) const override;
  bool getBloom(BloomSource &bloom) const override;
};

} // namespace celeste::game

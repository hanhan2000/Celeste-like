#pragma once

#include "engine/animation/wiggler.h"
#include "engine/render/texture.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/render/lighting/bloom_source.h"
#include "game/render/lighting/light_source.h"

#include <random>
#include <vector>

namespace celeste::game {

class TextureAtlas;
struct EntityData;
class Room;

class Refill : public Obstacle, public LightEmitter, public BloomEmitter {
private:
  Room &room;
  math::Vec2 position;
  bool twoDashes = false;
  bool oneUse = false;
  bool hidden = false;
  bool flashVisible = false;
  float respawnTimer = 0.0f;
  float shatterTimer = 0.0f;
  float shatterDirection = 0.0f;
  float time = 0.0f;
  float sineCounter = 0.0f;
  float lightAlpha = 1.0f;
  float flashTimer = 0.0f;
  float flashTime = 0.0f;
  float glowTimer = 0.0f;

  std::mt19937 random;
  animation::Wiggler wiggler;

  std::vector<render::Subtexture> idleFrames;
  std::vector<render::Subtexture> flashFrames;
  render::Subtexture outlineFrame;

  bool hits(const Player &player) const;
  float bobOffset() const;
  void respawn();

public:
  Refill(Room &room, const math::Vec2 &position, bool twoDashes, bool oneUse,
         const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void checkTrigger(Player &player) override;

  void trigger() override {}

  void update(float dt) override;

  void present(float) override {}

  void draw(render::Canvas2D &canvas) override;

  bool getLight(LightSource &light) const override;
  bool getBloom(BloomSource &bloom) const override;
};

} // namespace celeste::game

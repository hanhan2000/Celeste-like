#pragma once

#include "engine/audio/audio_types.h"
#include "engine/render/texture.h"
#include "game/entity/decorator/decorator.h"
#include "game/render/lighting/light_source.h"

#include <vector>

namespace celeste::game {

class Room;
class TextureAtlas;
struct EntityData;

class Bonfire : public Decorator, public LightEmitter {
private:
  math::Vec2 position;
  bool lit = false;
  float timer = 0.0f;
  std::vector<render::Subtexture> frames;

  LightSource light;
  audio::AudioHandle loopHandle = audio::INVALID_AUDIO_HANDLE;

  void startEffects();
  void stopEffects();

public:
  Bonfire(const math::Vec2 &position, bool lit, const TextureAtlas &atlas);

  static void spawn(Room &level, const EntityData &data);

  void onAttach() override;
  void onDetach() override;

  bool getLight(LightSource &light) const override;

  void setLit(bool value);

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game

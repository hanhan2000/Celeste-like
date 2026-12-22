#include "game/entity/decorator/bonfire.h"

#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/map/room.h"

#include <string>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *BONFIRE_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *BONFIRE_LOOP_SOUND =
    "audio/sfx/general/campfire_loop.ogg";
constexpr const char *BONFIRE_START_SOUND =
    "audio/sfx/general/campfire_start.ogg";

} // namespace

Bonfire::Bonfire(const Vec2 &position, bool lit, const TextureAtlas &atlas)
    : position(position), lit(lit) {
  this->getTransform().setPosition(position);
  this->light.position = position + Vec2{0.0f, -6.0f};
  this->light.color = Color{0.8588f, 0.4392f, 0.5765f, 1.0f};
  this->light.intensity = 1.0f;
  this->light.startRadius = 32.0f;
  this->light.endRadius = 64.0f;

  for (int i = 0; i < 16; ++i) {
    const std::string name =
        std::string("objects/campfire/fire") + (i < 10 ? "0" : "") +
        std::to_string(i);
    if (const Subtexture *frame = atlas.get(name))
      this->frames.push_back(*frame);
  }
}

void Bonfire::spawn(Room &level, const EntityData &data) {
  TextureAtlas *atlas =
      level.getScene().getAssets().load<TextureAtlas>(BONFIRE_ATLAS);
  if (atlas == nullptr)
    return;

  const Vec2 position{
      static_cast<float>(level.getAsset().getX()) + data.x,
      static_cast<float>(level.getAsset().getY()) + data.y};
  const bool lit = data.getString("mode") == "lit";

  Bonfire &bonfire = level.spawn<Bonfire>(position, lit, *atlas);
  bonfire.setOrder(level.getRenderOrder() + 3000);
}

void Bonfire::onAttach() {
  if (this->lit)
    this->startEffects();
}

void Bonfire::onDetach() { this->stopEffects(); }

bool Bonfire::getLight(LightSource &light) const {
  if (!this->lit || !this->isVisible())
    return false;

  light = this->light;
  return true;
}

void Bonfire::setLit(bool value) {
  if (this->lit == value)
    return;

  this->lit = value;
  if (this->lit)
    this->startEffects();
  else
    this->stopEffects();
}

void Bonfire::startEffects() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  if (this->loopHandle != audio::INVALID_AUDIO_HANDLE)
    return;

  audio::AudioManager *audio = scene->getService<audio::AudioManager>();
  if (audio == nullptr)
    return;

  audio::AudioClip *loop = scene->getAssets().load<audio::AudioClip>(
      BONFIRE_LOOP_SOUND);
  if (loop != nullptr)
    this->loopHandle =
        audio->play(*loop, audio::AudioPlayOptions{
                                .volume = 1.0f,
                                .loop = true,
                                .group = audio::AudioGroup::Ambience,
                            });

  if (audio::AudioClip *start = scene->getAssets().load<audio::AudioClip>(
          BONFIRE_START_SOUND))
    audio->play(*start, audio::AudioPlayOptions{
                            .volume = 1.0f,
                            .group = audio::AudioGroup::Gameplay,
                        });
}

void Bonfire::stopEffects() {
  if (this->loopHandle == audio::INVALID_AUDIO_HANDLE)
    return;

  Scene *scene = this->getScene();
  audio::AudioManager *audio =
      scene != nullptr ? scene->getService<audio::AudioManager>() : nullptr;
  if (audio != nullptr)
    audio->stop(this->loopHandle);
  this->loopHandle = audio::INVALID_AUDIO_HANDLE;
}

void Bonfire::update(float dt) {
  if (this->lit)
    this->timer += dt;
}

void Bonfire::draw(Canvas2D &canvas) {
  if (this->frames.empty())
    return;

  const std::size_t index =
      this->lit
          ? static_cast<std::size_t>(this->timer * 14.0f) % this->frames.size()
          : 0;
  const Subtexture &frame = this->frames[index];
  const float sourceWidth = frame.getSourceWidth();
  const float sourceHeight = frame.getSourceHeight();
  canvas.draw(frame, this->position.getX() - sourceWidth * 0.5f,
              this->position.getY() - sourceHeight,
              this->lit ? Color::WHITE : Color{0.4f, 0.4f, 0.4f, 1.0f}, 0);
}

} // namespace celeste::game

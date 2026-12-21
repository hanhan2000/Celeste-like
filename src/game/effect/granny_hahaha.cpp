#include "game/effect/granny_hahaha.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "game/asset/texture_atlas.h"
#include "game/render/depth.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::render;

bool GrannyHahaha::load(AssetScope &assets) {
  TextureAtlas *atlas =
      assets.load<TextureAtlas>("atlases/Gameplay0/index.json");
  if (atlas == nullptr)
    return false;

  std::array<Subtexture, FRAME_COUNT> loaded;
  for (int i = 0; i < FRAME_COUNT; i++) {
    char name[64];
    std::snprintf(name, sizeof(name), "characters/oldlady/ha%02d", i);

    const Subtexture *frame = atlas->get(name);
    if (frame == nullptr)
      return false;

    loaded[static_cast<std::size_t>(i)] = *frame;
  }

  this->frames = loaded;
  return true;
}

void GrannyHahaha::setEnabled(bool enabled) {
  if (this->enabled == enabled)
    return;

  this->enabled = enabled;
  if (!enabled)
    return;

  this->spawnTimer = 0.0f;
  this->burstCount = 0;
}

void GrannyHahaha::update(float dt) {
  if (this->enabled) {
    this->spawnTimer -= dt;
    if (this->spawnTimer <= 0.0f) {
      this->entries.emplace_back();
      this->burstCount++;
      if (this->burstCount >= BURST_SIZE) {
        this->burstCount = 0;
        this->spawnTimer = REST_INTERVAL;
      } else {
        this->spawnTimer = SPAWN_INTERVAL;
      }
    }
  }

  this->entries.erase(
      std::remove_if(this->entries.begin(), this->entries.end(),
                     [](const Ha &ha) { return ha.elapsed > LIFETIME; }),
      this->entries.end());

  for (Ha &ha : this->entries)
    ha.elapsed += dt;
}

void GrannyHahaha::draw(Canvas2D &canvas, float grannyX,
                        float grannyY) const {
  for (const Ha &ha : this->entries) {
    const float progress = ha.elapsed / LIFETIME;
    const int step = std::min(
        static_cast<int>(progress * SEQUENCE_LENGTH), SEQUENCE_LENGTH - 1);
    const Subtexture &frame = this->frames[FRAME_SEQUENCE[step]];
    if (frame.isEmpty())
      continue;

    const float x = grannyX + ORIGIN_OFFSET_X + progress * TRAVEL_X;
    const float y = grannyY + ORIGIN_OFFSET_Y + START_OFFSET_Y -
                    std::sin(progress * WAVE_FREQUENCY) * WAVE_AMPLITUDE +
                    progress * TRAVEL_Y;

    canvas.draw(frame, x - frame.getSourceWidth() * 0.5f,
                y - frame.getSourceHeight() * 0.5f, Color::WHITE,
                static_cast<int>(GameDepth::GrannyHahaha));
  }
}

} // namespace celeste::game

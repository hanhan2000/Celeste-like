#pragma once

#include "engine/render/texture.h"

#include <array>
#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class Canvas2D;
}

namespace celeste::game {

// 奶奶大笑时向右上方飘出的 HA HA 逐帧特效
class GrannyHahaha {
private:
  struct Ha {
    float elapsed = 0.0f;
  };

  static constexpr int FRAME_COUNT = 10;
  static constexpr int SEQUENCE_LENGTH = 16;

  static constexpr float FRAME_DURATION = 0.15f;
  static constexpr float LIFETIME = FRAME_DURATION * SEQUENCE_LENGTH;

  static constexpr float SPAWN_INTERVAL = 0.6f;
  static constexpr float REST_INTERVAL = 1.5f;
  static constexpr int BURST_SIZE = 3;

  static constexpr float ORIGIN_OFFSET_X = 8.0f;
  static constexpr float ORIGIN_OFFSET_Y = -4.0f;
  static constexpr float START_OFFSET_Y = -10.0f;
  static constexpr float TRAVEL_X = 60.0f;
  static constexpr float TRAVEL_Y = -16.0f;
  static constexpr float WAVE_AMPLITUDE = 4.0f;
  static constexpr float WAVE_FREQUENCY = 13.0f;

  static constexpr std::array<int, SEQUENCE_LENGTH> FRAME_SEQUENCE{
      0, 1, 0, 1, 0, 1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  std::array<render::Subtexture, FRAME_COUNT> frames;
  std::vector<Ha> entries;
  float spawnTimer = 0.0f;
  int burstCount = 0;
  bool enabled = false;

public:
  bool load(asset::AssetScope &assets);

  void setEnabled(bool enabled);
  void update(float dt);

  void draw(render::Canvas2D &canvas, float grannyX, float grannyY) const;
};

} // namespace celeste::game

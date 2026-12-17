#pragma once

#include "engine/particle/particle.h"

#include <array>
#include <cstddef>
#include <memory>
#include <vector>

class Paint;

enum class ParticleLayer {
  Background,
  Front,
  Foreground,
};

class ParticleManager {
private:
  static constexpr std::size_t LAYER_COUNT = 3;

  std::array<std::vector<std::unique_ptr<Particle>>, LAYER_COUNT> layers;

public:
  void add(ParticleLayer layer, std::unique_ptr<Particle> particle);

  void update(float dt);

  void draw(Paint &paint, ParticleLayer layer);

  void clear();
};

#pragma once

#include "engine/particle/particle.h"
#include "engine/service/service.h"

#include <map>
#include <memory>
#include <vector>

class Canvas2D;

class ParticleManager : public Service {
private:
  std::map<int, std::vector<std::unique_ptr<Particle>>> groups;

public:
  void shutdown() override;

  void add(int depth, std::unique_ptr<Particle> particle);

  void update(float dt);

  void present(float alpha);

  void draw(Canvas2D &canvas);

  void clear();
};

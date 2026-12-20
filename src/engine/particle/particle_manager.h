#pragma once

#include "engine/particle/particle.h"
#include "engine/service/service.h"

#include <map>
#include <memory>
#include <vector>

namespace celeste::render {
class Canvas2D;
}

namespace celeste::particle {

class ParticleManager : public service::Service {
private:
  std::map<int, std::vector<std::unique_ptr<Particle>>> groups;

public:
  void shutdown() override;

  void add(int depth, std::unique_ptr<Particle> particle);

  void update(float dt);

  void present(float alpha);

  void draw(render::Canvas2D &canvas);

  void clear();
};

} // namespace celeste::particle

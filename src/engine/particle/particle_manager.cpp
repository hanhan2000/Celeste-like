#include "engine/particle/particle_manager.h"

#include <algorithm>
#include <utility>

namespace celeste::particle {

using namespace celeste::render;

void ParticleManager::shutdown() { this->clear(); }

void ParticleManager::add(int depth, std::unique_ptr<Particle> particle) {
  if (particle == nullptr)
    return;

  this->groups[depth].push_back(std::move(particle));
}

void ParticleManager::update(float dt) {
  for (auto it = this->groups.begin(); it != this->groups.end();) {
    auto &particles = it->second;

    for (auto &particle : particles)
      particle->update(dt);

    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
                       [](const std::unique_ptr<Particle> &particle) {
                         return !particle->isAlive();
                       }),
        particles.end());

    if (particles.empty())
      it = this->groups.erase(it);
    else
      ++it;
  }
}

void ParticleManager::present(float alpha) {
  for (auto &group : this->groups)
    for (auto &particle : group.second)
      particle->present(alpha);
}

void ParticleManager::draw(Canvas2D &canvas) {
  for (auto it = this->groups.rbegin(); it != this->groups.rend(); ++it) {
    const int depth = it->first;
    for (const auto &particle : it->second) {
      if (particle->isAlive())
        particle->draw(canvas, depth);
    }
  }
}

void ParticleManager::clear() { this->groups.clear(); }

} // namespace celeste::particle

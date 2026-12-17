#include "engine/particle/particle_manager.h"

#include <algorithm>
#include <utility>

void ParticleManager::add(ParticleLayer layer,
                          std::unique_ptr<Particle> particle) {
  if (particle == nullptr)
    return;

  this->layers[static_cast<std::size_t>(layer)].push_back(std::move(particle));
}

void ParticleManager::update(float dt) {
  for (auto &layer : this->layers) {
    for (auto &particle : layer)
      particle->update(dt);

    layer.erase(std::remove_if(layer.begin(), layer.end(),
                               [](const std::unique_ptr<Particle> &particle) {
                                 return !particle->isAlive();
                               }),
                layer.end());
  }
}

void ParticleManager::draw(Paint &paint, ParticleLayer layer) {
  for (const auto &particle : this->layers[static_cast<std::size_t>(layer)]) {
    if (particle->isAlive())
      particle->draw(paint);
  }
}

void ParticleManager::clear() {
  for (auto &layer : this->layers)
    layer.clear();
}

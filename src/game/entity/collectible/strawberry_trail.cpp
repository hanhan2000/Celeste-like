#include "game/entity/collectible/strawberry_trail.h"

#include "game/entity/collectible/strawberry.h"

#include <cstddef>

namespace celeste::game {

using namespace celeste::math;

void StrawberryTrail::update(const Vec2 &anchor, float dt) {
  this->sampleTimer += dt;
  while (this->sampleTimer >= StrawberryTrail::SAMPLE_INTERVAL) {
    this->sampleTimer -= StrawberryTrail::SAMPLE_INTERVAL;

    if (!this->points.empty() &&
        (anchor - this->points.front()).length() <
            StrawberryTrail::MIN_SAMPLE_DISTANCE)
      continue;

    this->points.insert(this->points.begin(), anchor);
    if (this->points.size() > StrawberryTrail::MAX_POINTS)
      this->points.pop_back();
  }
}

void StrawberryTrail::add(Strawberry &strawberry) {
  this->followers.push_back(&strawberry);
}

void StrawberryTrail::remove(const Strawberry &strawberry) {
  for (auto it = this->followers.begin(); it != this->followers.end(); ++it) {
    if (*it != &strawberry)
      continue;

    this->followers.erase(it);
    return;
  }
}

int StrawberryTrail::indexOf(const Strawberry &strawberry) const {
  for (std::size_t i = 0; i < this->followers.size(); ++i)
    if (this->followers[i] == &strawberry)
      return static_cast<int>(i);

  return -1;
}

bool StrawberryTrail::isFirst(const Strawberry &strawberry) const {
  const int index = this->indexOf(strawberry);
  if (index < 0)
    return false;

  for (int i = index - 1; i >= 0; --i)
    if (!this->followers[static_cast<std::size_t>(i)]->isGolden())
      return false;

  return true;
}

bool StrawberryTrail::getTarget(int followIndex, Vec2 &target) const {
  if (followIndex < 0)
    return false;

  const std::size_t pointIndex =
      static_cast<std::size_t>(followIndex + 1) *
      StrawberryTrail::POINTS_PER_FOLLOWER;
  if (pointIndex >= this->points.size())
    return false;

  target = this->points[pointIndex];
  return true;
}

void StrawberryTrail::clear() {
  this->followers.clear();
  this->points.clear();
  this->sampleTimer = 0.0f;
}

} // namespace celeste::game

#pragma once

#include "engine/math/vec.h"

#include <vector>

namespace celeste::game {

class Strawberry;

// 对应原版 Leader + Follower 的位置历史与跟随队列
class StrawberryTrail {
private:
  static constexpr float SAMPLE_INTERVAL = 0.02f;
  static constexpr float MIN_SAMPLE_DISTANCE = 3.0f;
  static constexpr int MAX_POINTS = 350;
  static constexpr int POINTS_PER_FOLLOWER = 5;

  std::vector<Strawberry *> followers;
  std::vector<math::Vec2> points;
  float sampleTimer = 0.0f;

public:
  void update(const math::Vec2 &anchor, float dt);

  void add(Strawberry &strawberry);

  void remove(const Strawberry &strawberry);

  int indexOf(const Strawberry &strawberry) const;

  bool isFirst(const Strawberry &strawberry) const;

  bool getTarget(int followIndex, math::Vec2 &target) const;

  void clear();
};

} // namespace celeste::game

#include "engine/animation/animation.h"

#include <algorithm>

namespace celeste::animation {

int Animation::getFrameIndex(float time) const {
  if (this->frames.empty())
    return -1;

  if (time < 0.0f)
    time = 0.0f;

  const auto it = std::upper_bound(
      this->frames.begin(), this->frames.end(), time,
      [](float value, const std::unique_ptr<Frame> &frame) {
        return value < frame->getIn();
      });

  return std::max(0, static_cast<int>(it - this->frames.begin()) - 1);
}

const Frame *Animation::getFrame(float time) const {
  const int index = this->getFrameIndex(time);
  if (index < 0)
    return nullptr;

  return this->frames[static_cast<size_t>(index)].get();
}

float Animation::getDuration() const {
  if (this->frames.empty())
    return 0.0f;

  return this->frames.back()->getOut();
}

bool Animation::isLoop() const { return this->loop; }

} // namespace celeste::animation

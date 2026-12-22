#include "engine/animation/animation_player.h"
#include <algorithm>
#include <cmath>

namespace celeste::animation {

void AnimationPlayer::play(Animation *animation, float speed) {
  this->animation = animation;
  this->speed = speed;
  this->elapsed = 0.0f;
}

void AnimationPlayer::update(float dt) {
  if (this->animation == nullptr)
    return;

  const float duration = this->animation->getDuration();
  if (duration <= 0.0f) {
    this->elapsed = 0.0f;
    return;
  }

  this->elapsed += dt * this->speed;

  if (this->animation->isLoop())
    this->elapsed = std::fmod(this->elapsed, duration);
  else
    this->elapsed = std::min(this->elapsed, duration);

  if (this->elapsed < 0.0f)
    this->elapsed = 0.0f;
}

float AnimationPlayer::getSpeed() const { return this->speed; }

void AnimationPlayer::setSpeed(float speed) { this->speed = speed; }

const Frame *AnimationPlayer::getCurrentFrame() const {
  if (this->animation == nullptr)
    return nullptr;

  return this->animation->getFrame(this->elapsed);
}

int AnimationPlayer::getCurrentFrameIndex() const {
  if (this->animation == nullptr)
    return -1;

  return this->animation->getFrameIndex(this->elapsed);
}

bool AnimationPlayer::isFinished() const {
  if (this->animation == nullptr || this->animation->isLoop())
    return false;

  const float duration = this->animation->getDuration();
  return duration > 0.0f && this->elapsed >= duration;
}

float AnimationPlayer::getElapsed() const { return this->elapsed; }

} // namespace celeste::animation

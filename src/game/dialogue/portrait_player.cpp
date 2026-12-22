#include "game/dialogue/portrait_player.h"

#include <algorithm>

namespace celeste::game {

void PortraitPlayer::clear() {
  this->sprite = nullptr;
  this->animation = nullptr;
  this->animationId.clear();
  this->frameIndex = 0;
  this->timer = 0.0f;
  this->finished = false;
}

void PortraitPlayer::setSprite(const PortraitSpriteData *value) {
  if (this->sprite == value)
    return;

  this->sprite = value;
  this->animation = nullptr;
  this->animationId.clear();
  this->frameIndex = 0;
  this->timer = 0.0f;
  this->finished = false;
}

bool PortraitPlayer::play(const std::string &id, bool restart) {
  if (this->sprite == nullptr)
    return false;
  if (!restart && !this->finished && this->animationId == id)
    return true;

  const PortraitAnimation *next = this->sprite->getAnimation(id);
  if (next == nullptr || next->frames.empty())
    return false;

  this->animation = next;
  this->animationId = id;
  this->frameIndex = 0;
  this->timer = 0.0f;
  this->finished = false;
  return true;
}

void PortraitPlayer::update(float dt) {
  if (this->animation == nullptr || this->finished)
    return;
  if (this->animation->frames.empty() || this->animation->delay <= 0.0f) {
    this->finished = true;
    return;
  }

  this->timer += dt;
  while (this->timer >= this->animation->delay) {
    this->timer -= this->animation->delay;
    this->frameIndex++;
    if (this->frameIndex <
        static_cast<int>(this->animation->frames.size()))
      continue;

    if (this->animation->next.empty()) {
      // 没有 goto 的动画停在最后一帧
      this->frameIndex =
          static_cast<int>(this->animation->frames.size()) - 1;
      this->finished = true;
      this->timer = 0.0f;
      return;
    }

    const PortraitLink *next = this->chooseNext();
    const PortraitAnimation *nextAnimation =
        next != nullptr ? this->sprite->getAnimation(next->animation)
                        : nullptr;
    if (nextAnimation == nullptr || nextAnimation->frames.empty() ||
        nextAnimation->delay <= 0.0f) {
      this->finished = true;
      this->timer = 0.0f;
      return;
    }

    this->animation = nextAnimation;
    this->animationId = next->animation;
    this->frameIndex = 0;
  }
}

const PortraitLink *PortraitPlayer::chooseNext() {
  if (this->animation == nullptr || this->animation->next.empty())
    return nullptr;

  float total = 0.0f;
  for (const PortraitLink &link : this->animation->next)
    total += std::max(link.weight, 0.0f);
  if (total <= 0.0f)
    return nullptr;

  std::uniform_real_distribution<float> distribution(0.0f, total);
  const float pick = distribution(this->random);
  float accumulated = 0.0f;
  for (const PortraitLink &link : this->animation->next) {
    accumulated += std::max(link.weight, 0.0f);
    if (pick < accumulated)
      return &link;
  }
  return &this->animation->next.back();
}

const PortraitFrame *PortraitPlayer::getFrame() const {
  if (this->animation == nullptr || this->frameIndex < 0 ||
      this->frameIndex >=
          static_cast<int>(this->animation->frames.size()))
    return nullptr;

  return &this->animation->frames[this->frameIndex];
}

} // namespace celeste::game

#include "engine/animation/animation_parameter.h"

namespace celeste::animation {

bool AnimationParameters::getBool(const std::string &name) const {
  const auto it = this->bools.find(name);

  if (it == this->bools.end())
    return false;

  return it->second;
}

void AnimationParameters::setBool(const std::string &name, bool value) {
  this->bools.insert_or_assign(name, value);
}

float AnimationParameters::getFloat(const std::string &name) const {
  const auto it = this->floats.find(name);

  if (it == this->floats.end())
    return 0.0f;

  return it->second;
}

void AnimationParameters::setFloat(const std::string &name, float value) {
  this->floats.insert_or_assign(name, value);
}

bool AnimationParameters::getTrigger(const std::string &name) const {
  return this->triggers.contains(name);
}

void AnimationParameters::setTrigger(const std::string &name) {
  this->triggers.insert(name);
}

bool AnimationParameters::consumeTrigger(const std::string &name) {
  if (!this->triggers.contains(name))
    return false;

  this->triggers.erase(name);
  return true;
}

} // namespace celeste::animation

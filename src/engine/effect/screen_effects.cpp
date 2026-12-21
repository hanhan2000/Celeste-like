#include "engine/effect/screen_effects.h"

#include <algorithm>

namespace celeste::effect {

void ScreenEffects::remove(ScreenEffect &effect) {
  auto it = std::find_if(this->effects.begin(), this->effects.end(),
                         [&effect](const std::unique_ptr<ScreenEffect> &item) {
                           return item.get() == &effect;
                         });

  if (it != this->effects.end())
    this->effects.erase(it);
}

void ScreenEffects::update(double dt) {
  for (std::unique_ptr<ScreenEffect> &effect : this->effects) {
    if (effect == nullptr)
      continue;
    effect->update(dt);
  }
}

} // namespace celeste::effect

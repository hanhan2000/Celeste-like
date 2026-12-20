#include "engine/effect/screen_effects.h"

namespace celeste::effect {

void ScreenEffects::update(double dt) {
  for (std::unique_ptr<ScreenEffect> &effect : this->effects) {
    if (effect == nullptr)
      continue;
    effect->update(dt);
  }
}

} // namespace celeste::effect

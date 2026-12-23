#include "game/entity/player/player_flash.h"

namespace celeste::game {

using namespace celeste::render;

void PlayerFlash::update(float dt) {
  this->timer += dt;
  if (this->timer < PlayerFlash::INTERVAL)
    return;

  this->timer -= PlayerFlash::INTERVAL;
  this->visible = !this->visible;
}

Color PlayerFlash::getColor(bool tired) const {
  if (!tired || !this->visible)
    return Color::WHITE;

  return PlayerFlash::TIRED_COLOR;
}

} // namespace celeste::game

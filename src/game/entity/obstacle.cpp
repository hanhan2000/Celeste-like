#include "game/entity/obstacle.h"

#include <memory>

Obstacle::Obstacle() {
  this->attribute = std::make_unique<SimpleAttribute>();
}

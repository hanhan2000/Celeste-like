#pragma once

#include "engine/engine.h"

namespace celeste::game {

class Game : public Engine {
public:
  Game();

protected:
  void onStartup() override;
};

} // namespace celeste::game

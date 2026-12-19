#pragma once

#include "engine/engine.h"

class Game : public Engine {
public:
  Game();

protected:
  void onStartup() override;
};

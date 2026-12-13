#pragma once

#include "engine/asset/asset.h"
#include "engine/core/time.h"
#include "engine/input/controller.h"
#include "engine/window/window.h"

class Game {
private:
  Window window;
  WindowFrame windowFrame;

  AssetManager assetMananger;

  InputController *inputController;

  Time time;

public:
  Game();

  Game(const Game &) = delete;
  Game &operator=(const Game &) = delete;

  void run();
};

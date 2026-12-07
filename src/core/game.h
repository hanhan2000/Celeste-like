#pragma once

#include "asset/asset.h"
#include "input/controller.h"
#include "window/window.h"

class Game {
private:
  Window window;
  WindowFrame windowFrame;

  AssetManager assetMananger;

  InputController *inputController;

public:
  Game();

  Game(const Game &) = delete;
  Game &operator=(const Game &) = delete;

  void run();
};

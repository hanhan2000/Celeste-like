#pragma once

#include "asset/asset.h"
#include "window/window.h"

class Game {
private:
  Window window;
  WindowFrame windowFrame;

  AssetManager assetMananger;

public:
  Game();

  Game(const Game &) = delete;
  Game &operator=(const Game &) = delete;

  void run();
};

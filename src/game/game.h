#pragma once

#include "engine/asset/asset.h"
#include "engine/core/time.h"
#include "engine/core/viewport.h"
#include "engine/input/controller.h"
#include "engine/window/window.h"

class Game {
private:
  Window window;
  WindowFrame windowFrame;

  AssetManager assetMananger;

  InputController *inputController;

  Time time;

  Viewport *gameViewport = new SimpleTargetViewport();

public:
  Game();
  ~Game() { delete this->gameViewport; }

  Game(const Game &) = delete;
  Game &operator=(const Game &) = delete;

  void run();
};

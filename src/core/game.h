#pragma once

#include "../window/window.h"

class Game {
private:
  Window window;
  WindowFrame windowFrame;

public:
  Game();

  void run();
};

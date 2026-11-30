#include "game.h"

#include <GLFW/glfw3.h>

Game::Game() {
  Window window;
  window.createWindow(800, 600, "Celeste-like");

  this->window = window;
}

void Game::run() {
  while (!this->window.shouldClose()) {
    this->window.pollEvents();

    this->window.swapBuffers();
  }

  this->window.destroy();
}

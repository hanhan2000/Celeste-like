#include "game.h"

#include "game/scene/title_scene.h"

#include <memory>

namespace {

EngineConfig makeConfig() {
  EngineConfig config;
  config.title = "Celeste-like";
  config.windowWidth = 800;
  config.windowHeight = 600;
  config.assetRoot = CELESTE_ASSET_DIR;
  return config;
}

} // namespace

Game::Game() : Engine(makeConfig()) {}

void Game::onStartup() { this->setScene(std::make_unique<TitleScene>()); }

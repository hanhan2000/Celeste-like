#include "game.h"

#include "game/asset/map_asset.h"
#include "game/scene/scene.h"

#include <memory>

namespace {

EngineConfig makeConfig() {
  EngineConfig config;
  config.title = "Celeste-like";
  config.windowWidth = 800;
  config.windowHeight = 600;
  config.assetRoot = CELESTE_ASSET_DIR;
  config.viewport = ViewportConfig{.width = 320,
                                   .height = 180,
                                   .useRenderTarget = true,
                                   .fit = ViewportConfig::Fit::INTEGER_SCALE};
  return config;
}

} // namespace

Game::Game() : Engine(makeConfig()) {}

void Game::onStartup() {
  MapAsset *map = this->getAssetManager().get<MapAsset>("map/0-Intro.bin");

  this->setScene(std::make_unique<GameScene>(this->getAssetManager(),
                                             this->getInputController(), map));
}

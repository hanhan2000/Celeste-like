#include "game.h"

#include "engine/asset/asset.h"
#include "engine/render/render_presentation.h"
#include "game/asset/importer/binary_map_importer.h"
#include "game/asset/importer/json_player_animation_importer.h"
#include "game/asset/importer/json_texture_atlas_importer.h"
#include "game/scene/title/title_scene.h"

#include <memory>

namespace celeste::game {

using namespace celeste::render;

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

Game::Game() : Engine(makeConfig()) {
  asset::AssetManager &assets = this->getAssetManager();
  assets.registerImporter<TextureAtlas>(
      std::make_shared<JsonTextureAtlasImporter>());
  assets.registerImporter<PlayerAnimation>(
      std::make_shared<JsonPlayerAnimationImporter>());
  assets.registerImporter<MapAsset>(
      std::make_shared<BinaryMapImporter>());
}

void Game::onStartup() {
  RenderPresentation presentation;
  presentation.viewport = ViewportConfig{
      .width = 1920,
      .height = 1080,
      .pixelSnap = true,
      .fit = ViewportConfig::Fit::CONTINUOUS,
      .filter = ViewportConfig::Filter::LINEAR,
  };
  presentation.pipeline = RenderPipelineType::Forward3D;

  this->getSceneManager().start(
      presentation, [] { return std::make_unique<TitleScene>(); });
}

} // namespace celeste::game

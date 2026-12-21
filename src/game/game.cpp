#include "game.h"

#include "engine/asset/asset.h"
#include "engine/render/render_presentation.h"
#include "game/asset/importer/binary_map_importer.h"
#include "game/asset/importer/json_animation_importer.h"
#include "game/asset/importer/json_dialogue_importer.h"
#include "game/asset/importer/json_script_importer.h"
#include "game/asset/importer/json_texture_atlas_importer.h"
#include "game/save/save_manager.h"
#include "game/scene/title/title_scene.h"

#include <cstdlib>
#include <filesystem>
#include <memory>

namespace celeste::game {

using namespace celeste::render;

namespace {

constexpr const char *SAVE_DIRECTORY_NAME = "Celeste-like";
constexpr const char *SAVE_SUBDIRECTORY_NAME = "saves";

EngineConfig makeConfig() {
  EngineConfig config;
  config.title = "Celeste-like";
  config.windowWidth = 800;
  config.windowHeight = 600;
  config.assetRoot = CELESTE_ASSET_DIR;
  return config;
}

std::filesystem::path getEnvironmentPath(const char *name) {
  const char *value = std::getenv(name);
  if (value == nullptr || *value == '\0')
    return {};
  return std::filesystem::path(value);
}

std::filesystem::path resolveSaveDirectory() {
#if defined(_WIN32)
  const std::filesystem::path appData = getEnvironmentPath("APPDATA");
  if (!appData.empty())
    return appData / SAVE_DIRECTORY_NAME / SAVE_SUBDIRECTORY_NAME;
#elif defined(__APPLE__)
  const std::filesystem::path home = getEnvironmentPath("HOME");
  if (!home.empty())
    return home / "Library" / "Application Support" / SAVE_DIRECTORY_NAME /
           SAVE_SUBDIRECTORY_NAME;
#else
  const std::filesystem::path dataHome = getEnvironmentPath("XDG_DATA_HOME");
  if (!dataHome.empty())
    return dataHome / SAVE_DIRECTORY_NAME / SAVE_SUBDIRECTORY_NAME;

  const std::filesystem::path home = getEnvironmentPath("HOME");
  if (!home.empty())
    return home / ".local" / "share" / SAVE_DIRECTORY_NAME /
           SAVE_SUBDIRECTORY_NAME;
#endif
  return std::filesystem::current_path() / SAVE_SUBDIRECTORY_NAME;
}

} // namespace

Game::Game() : Engine(makeConfig()) {
  this->addService<SaveManager>(resolveSaveDirectory());

  asset::AssetManager &assets = this->getAssetManager();
  assets.registerImporter<TextureAtlas>(
      std::make_shared<JsonTextureAtlasImporter>());
  assets.registerImporter<Animation>(std::make_shared<JsonAnimationImporter>());
  assets.registerImporter<MapAsset>(std::make_shared<BinaryMapImporter>());
  assets.registerImporter<DialogueAsset>(
      std::make_shared<JsonDialogueImporter>());
  assets.registerImporter<script::ScriptAsset>(
      std::make_shared<JsonScriptImporter>());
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
  presentation.postProcess.glowEnabled = true;
  presentation.postProcess.glowThreshold = 0.25f;
  presentation.postProcess.glowStrength = 0.45f;

  this->getSceneManager().start(presentation,
                                [] { return std::make_unique<TitleScene>(); });
}

} // namespace celeste::game

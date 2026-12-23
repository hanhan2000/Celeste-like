#include "game.h"

#include "engine/asset/asset.h"
#include "engine/audio/default_audio_backend.h"
#include "engine/render/render_service.h"
#include "engine/render/view_renderer.h"
#include "game/audio/audio_director.h"
#include "game/audio/master_output.h"
#include "game/asset/importer/binary_map_importer.h"
#include "game/asset/importer/json_animation_importer.h"
#include "game/asset/importer/json_dialogue_importer.h"
#include "game/asset/importer/json_portrait_importer.h"
#include "game/asset/importer/json_textbox_importer.h"
#include "game/asset/importer/json_texture_atlas_importer.h"
#include "game/map/map_service.h"
#include "game/render/game_renderers.h"
#include "game/render/lighting/lighting_feature.h"
#include "game/save/save_manager.h"
#include "game/scene/overworld/overworld_scene.h"

#include <cstdio>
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
  config.audioBackendFactory = [] {
    return std::make_unique<celeste::audio::DefaultAudioBackend>(
        std::make_unique<MasterOutput>(), nullptr);
  };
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
  this->addService<AudioDirector>();
  this->addService<MapService>();
  this->addService<GameRenderers>();

  asset::AssetManager &assets = this->getAssetManager();
  assets.registerImporter<TextureAtlas>(
      std::make_shared<JsonTextureAtlasImporter>());
  assets.registerImporter<Animation>(std::make_shared<JsonAnimationImporter>());
  assets.registerImporter<MapAsset>(std::make_shared<BinaryMapImporter>());
  assets.registerImporter<DialogueAsset>(
      std::make_shared<JsonDialogueImporter>());
  assets.registerImporter<PortraitAsset>(
      std::make_shared<JsonPortraitImporter>());
  assets.registerImporter<TextboxAsset>(
      std::make_shared<JsonTextboxImporter>());
}

void Game::onStartup() {
  ViewRendererDesc worldRenderer;
  worldRenderer.features.push_back(ViewRendererFeatureDesc{
      .stage = RenderFeatureStage::AfterScene,
      .factory = [] { return std::make_unique<LightingFeature>(); },
  });

  GameRenderers *renderers = this->getService<GameRenderers>();
  if (renderers != nullptr) {
    renderers->world = this->getRenderService().registerViewRenderer(
        "CelesteWorld", std::move(worldRenderer));
  }
  if (renderers == nullptr || !renderers->world)
    std::fprintf(stderr, "世界渲染器注册失败\n");

  this->getSceneManager().start(
      [] {
        return std::make_unique<OverworldScene>(
            OverworldScene::StartStage::Title);
      });
}

} // namespace celeste::game

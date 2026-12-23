#include "engine/engine.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_manager.h"
#include "engine/audio/importer/file_audio_clip_importer.h"
#include "engine/core/frame_info.h"
#include "engine/core/time.h"
#include "engine/input/input_router.h"
#include "engine/render/importer/json_bitmap_font_importer.h"
#include "engine/render/importer/json_canvas_material_importer.h"
#include "engine/render/importer/json_fullscreen_effect_importer.h"
#include "engine/render/importer/json_material_importer.h"
#include "engine/render/importer/obj_mesh_importer.h"
#include "engine/render/importer/png_texture_importer.h"
#include "engine/render/render_service.h"
#include "engine/window/window.h"

#include <chrono>
#include <cstdio>
#include <memory>
#include <utility>

namespace celeste {

using namespace celeste::asset;
using namespace celeste::audio;
using namespace celeste::core;
using namespace celeste::input;
using namespace celeste::render;
using namespace celeste::scene;
using namespace celeste::window;

namespace {

double nowSeconds() {
  const auto now = std::chrono::steady_clock::now();
  return std::chrono::duration<double>(now.time_since_epoch()).count();
}

window::GraphicsApi toGraphicsApi(rhi::Backend backend) {
  switch (backend) {
  case rhi::Backend::OpenGL:
    return window::GraphicsApi::OpenGL;
  }
  return window::GraphicsApi::OpenGL;
}

} // namespace

Engine::Engine(EngineConfig config)
    : config(std::move(config)), sceneManager(*this) {
  window::WindowDesc windowDesc;
  windowDesc.width = this->config.windowWidth;
  windowDesc.height = this->config.windowHeight;
  windowDesc.title = this->config.title;
  windowDesc.graphicsApi = toGraphicsApi(this->config.renderBackend);
  this->addService<Window>(std::move(windowDesc));

  RenderConfig renderConfig;
  renderConfig.backend = this->config.renderBackend;
  renderConfig.vsync = this->config.vsync;
  RenderService &renderService =
      this->addService<RenderService>(this->config.assetRoot, renderConfig);

  AssetManager &assetManager =
      this->addService<AssetManager>(this->config.assetRoot);
  assetManager.registerImporter<Mesh>(
      std::make_shared<ObjMeshImporter>(renderService));
  assetManager.registerImporter<Material>(
      std::make_shared<JsonMaterialImporter>(renderService));
  assetManager.registerImporter<CanvasMaterial>(
      std::make_shared<JsonCanvasMaterialImporter>());
  assetManager.registerImporter<FullscreenEffect>(
      std::make_shared<JsonFullscreenEffectImporter>());
  assetManager.registerImporter<Texture>(
      std::make_shared<PngTextureImporter>(renderService));
  assetManager.registerImporter<BitmapFont>(
      std::make_shared<JsonBitmapFontImporter>());
  assetManager.registerImporter<AudioClip>(
      std::make_shared<FileAudioClipImporter>());

  this->addService<InputRouter>();
  Time &time = this->addService<Time>();
  time.setFixedDelta(this->config.fixedUpdateDelta);
  this->addService<AudioManager>(std::move(this->config.audioBackendFactory));
}

Engine::~Engine() = default;

InputRouter &Engine::getInputRouter() {
  return *this->getService<InputRouter>();
}

RenderService &Engine::getRenderService() {
  return *this->getService<RenderService>();
}

AssetManager &Engine::getAssetManager() {
  return *this->getService<AssetManager>();
}

int Engine::run() {
  if (!this->services.initialize())
    return 1;

  Window *window = this->getService<Window>();
  RenderService *render = this->getService<RenderService>();
  InputRouter *input = this->getService<InputRouter>();
  Time *time = this->getService<Time>();
  AudioManager *audio = this->getService<AudioManager>();

  if (window == nullptr || render == nullptr || input == nullptr ||
      time == nullptr || audio == nullptr) {
    this->services.shutdown();
    return 1;
  }

  this->onStartup();

  if (this->sceneManager.getActiveScene() == nullptr) {
    std::fprintf(stderr, "当前场景为空\n");
    this->services.shutdown();
    return 1;
  }

  time->tick(nowSeconds());

  int exitCode = 0;

  while (!window->shouldClose()) {
    window->pollEvents();
    input->update();

    int frameBufferWidth = 0;
    int frameBufferHeight = 0;
    window->getFrameBufferSize(frameBufferWidth, frameBufferHeight);
    render->resizeSwapChain(frameBufferWidth, frameBufferHeight);

    time->tick(nowSeconds());

    const float simulationDelta =
        this->sceneManager.isPaused()
            ? 0.0f
            : time->getRealDelta() * time->getTimeScale();
    time->advanceSimulation(simulationDelta);

    while (time->consumeFixedStep())
      this->sceneManager.updateFixed(time->getFixedDelta());

    const FrameInfo frame{time->getRealDelta(),
                          time->getSimulationDelta(),
                          time->getInterpolationAlpha()};

    this->sceneManager.updateFrame(frame);

    audio->update();

    this->sceneManager.commit();

    RenderFramePacket packet;
    this->sceneManager.buildFrame(frame, packet);
    render->submitFrameAndWait(std::move(packet));
  }

  this->sceneManager.stop();
  this->onShutdown();
  this->services.shutdown();

  return exitCode;
}

void Engine::quit() {
  Window *window = this->getService<Window>();
  if (window != nullptr)
    window->requestClose();
}

} // namespace celeste

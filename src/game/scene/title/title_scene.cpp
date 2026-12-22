#include "game/scene/title/title_scene.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/effect/screen_effects.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_layer.h"
#include "engine/scene/scene_manager.h"
#include "game/effect/hires_snow.h"
#include "game/effect/screen_fade.h"
#include "game/effect/snowfall.h"
#include "game/effect/title_overlay.h"
#include "game/overworld/overworld_scene.h"
#include "game/save/save_data.h"
#include "game/save/save_manager.h"
#include "game/scene/scene.h"
#include "game/scene/title/file_select_layer.h"
#include "game/scene/title/logo_layer.h"
#include "game/scene/title/menu_layer.h"
#include "game/scene/ui_config.h"

#include <cstdio>
#include <memory>
#include <string>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::audio;
using namespace celeste::core;
using namespace celeste::effect;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *MUSIC_PATH = "audio/music/menu/level_select.ogg";
constexpr float MUSIC_VOLUME = 0.8f;
constexpr float MUSIC_FADE_IN_SECONDS = 0.5f;
constexpr float MUSIC_FADE_OUT_SECONDS = 0.4f;

constexpr const char *WIND_PATH = "audio/ambience/worldmap.ogg";
constexpr float WIND_VOLUME = 0.8f;
constexpr float WIND_FADE_IN_SECONDS = 0.5f;
constexpr float WIND_FADE_OUT_SECONDS = 0.4f;

constexpr float UI_SFX_VOLUME = 1.0f;

constexpr float LOGO_TO_MENU_FADE_OUT = 0.6f;
constexpr float LOGO_TO_MENU_FADE_IN = 0.3f;
constexpr float MENU_TO_LOGO_FADE_OUT = 0.2f;
constexpr float MENU_TO_LOGO_FADE_IN = 0.6f;
constexpr float TITLE_TO_GAME_FADE_OUT = 0.3f;
constexpr float TITLE_TO_GAME_FADE_IN = 0.3f;

std::string getAreaDisplayName(const std::string &mapKey) {
  if (mapKey == DEFAULT_MAP_ID)
    return "序幕";
  return mapKey;
}

} // namespace

TitleScene::TitleScene() : Scene(makeUiViewport()) {}

TitleScene::~TitleScene() = default;

bool TitleScene::onLoad(SceneContext &context) {
  AssetManager *assets = this->getService<AssetManager>();
  if (assets == nullptr)
    return false;

  render::WorldView view;
  view.world = &this->getRenderWorld();
  view.viewport = render::ViewportConfig{
      .width = 1920,
      .height = 1080,
      .pixelSnap = true,
      .fit = render::ViewportConfig::Fit::CONTINUOUS,
      .filter = render::ViewportConfig::Filter::LINEAR,
  };
  view.view2D = render::View2D{{0.0f, 0.0f}, {1920.0f, 1080.0f}};
  view.settings.render3D = true;

  render::ViewLayer scene3D;
  scene3D.source = render::ViewLayerSource::Scene3D;
  scene3D.postProcess = PostProcessConfig{
      .glowEnabled = true,
      .glowThreshold = 0.25f,
      .glowStrength = 0.45f,
  };
  view.layers.push_back(std::move(scene3D));

  render::ViewLayer worldCanvas;
  worldCanvas.source = render::ViewLayerSource::Canvas;
  worldCanvas.renderLayer = 0;
  view.layers.push_back(std::move(worldCanvas));

  this->addView(std::move(view));

  this->assets = assets;
  if (!FileSelectLayer::preload(context.getAssets()))
    return false;

  this->backdrop.load(context.getAssets());
  this->effects = std::make_unique<ScreenEffects>(this->getCanvasSpace());

  this->snowfall = this->effects->add<Snowfall>(context.getAssets());
  if (this->snowfall == nullptr)
    return false;
  this->snowfall->setVisible(false);

  this->foregroundEffects =
      std::make_unique<ScreenEffects>(this->getUiLayer().getCanvasSpace());
  this->snow = this->foregroundEffects->add<HiresSnow>(context.getAssets());
  if (this->snow == nullptr)
    return false;

  // 原版的加色光效覆盖整个标题界面，包括存档卡片等 UI
  if (this->foregroundEffects->add<TitleOverlay>(context.getAssets()) ==
      nullptr)
    return false;

  this->screenFade =
      std::make_unique<ScreenFade>(this->getUiLayer().getCanvasSpace());

  this->musicHandle = INVALID_AUDIO_HANDLE;
  this->windHandle = INVALID_AUDIO_HANDLE;
  return true;
}

void TitleScene::onEnter() {
  this->getLayers().push([this] { return this->createLogoLayer(false); });

  AudioManager *audio = this->getService<AudioManager>();
  if (audio == nullptr)
    return;

  AudioClip *music = this->assets->get<AudioClip>(MUSIC_PATH);
  if (music != nullptr)
    this->musicHandle =
        audio->play(*music, AudioPlayOptions{
                                .volume = MUSIC_VOLUME,
                                .pitch = 1.0f,
                                .loop = true,
                                .fadeInSeconds = MUSIC_FADE_IN_SECONDS,
                            });

  AudioClip *wind = this->assets->get<AudioClip>(WIND_PATH);
  if (wind != nullptr)
    this->windHandle =
        audio->play(*wind, AudioPlayOptions{
                               .volume = WIND_VOLUME,
                               .pitch = 1.0f,
                               .loop = true,
                               .fadeInSeconds = WIND_FADE_IN_SECONDS,
                           });
}

void TitleScene::onExit() {}

void TitleScene::onUnload() {
  this->fadeOutBackgroundAudio();

  this->transitionInputLock.reset();
  this->transitioning = false;
  this->screenFade.reset();
  this->backdrop.close();
  this->foregroundEffects.reset();
  this->snow = nullptr;
  this->effects.reset();
  this->snowfall = nullptr;
}

void TitleScene::fadeOutBackgroundAudio() {
  AudioManager *audio = this->getService<AudioManager>();
  if (audio != nullptr) {
    if (this->musicHandle != INVALID_AUDIO_HANDLE)
      audio->fadeOut(this->musicHandle, MUSIC_FADE_OUT_SECONDS);
    if (this->windHandle != INVALID_AUDIO_HANDLE)
      audio->fadeOut(this->windHandle, WIND_FADE_OUT_SECONDS);
  }

  this->musicHandle = INVALID_AUDIO_HANDLE;
  this->windHandle = INVALID_AUDIO_HANDLE;
}

std::unique_ptr<SceneLayer> TitleScene::createLogoLayer(bool animateEnter) {
  return std::make_unique<LogoLayer>(
      [this] {
        this->backdrop.close();
        if (this->snow != nullptr)
          this->snow->setParticleTarget(1.0f);
        if (this->snowfall != nullptr)
          this->snowfall->setVisible(false);
      },
      [this] { this->showMenu(LOGO_TO_MENU_FADE_OUT, LOGO_TO_MENU_FADE_IN); },
      [this](const char *path) { this->playUiSound(path); }, animateEnter);
}

std::unique_ptr<SceneLayer> TitleScene::createMenuLayer() {
  auto layer = std::make_unique<MenuLayer>(
      [this] {
        this->backdrop.open(this->getRenderWorld());
        if (this->snow != nullptr)
          this->snow->setParticleTarget(0.0f);
        if (this->snowfall != nullptr)
          this->snowfall->setVisible(true);
      },
      [this] { this->showLogo(); },
      [this](const char *path) { this->playUiSound(path); });

  layer->addItem("开始", [this] { this->showFileSelect(); });
  layer->addItem("选项", [] {});
  layer->addItem("制作人员", [] {});
  layer->addItem("退出", [this] { this->getContext().quit(); });
  return layer;
}

std::unique_ptr<SceneLayer> TitleScene::createFileSelectLayer() {
  SaveManager *saves = this->getService<SaveManager>();

  return std::make_unique<FileSelectLayer>(FileSelectCallbacks{
      .loadSlot =
          [saves](int index) {
            FileSelectSlot slot;
            if (saves == nullptr)
              return slot;

            const SaveLoadResult result = saves->inspect(index);
            if (result.status == SaveLoadStatus::NotFound)
              return slot;

            if (result.status != SaveLoadStatus::Loaded) {
              slot.status = FileSelectSlot::Status::Corrupted;
              return slot;
            }

            const SaveData &data = result.data;
            const std::string &area = data.currentSession
                                          ? data.currentSession->mapKey
                                          : data.lastArea;

            slot.status = FileSelectSlot::Status::Ready;
            slot.playerName = data.playerName;
            slot.areaName = getAreaDisplayName(area);
            slot.deaths = getTotalDeaths(data);
            slot.playTimeSeconds = getTotalPlayTimeSeconds(data);
            slot.assistMode = data.assistMode;
            slot.variantMode = data.variantMode;
            return slot;
          },
      .startHandler =
          [this](int index, const FileSelectSlot &slot) {
            return this->startGame(index, slot);
          },
      .deleteHandler =
          [saves](int index) {
            return saves != nullptr && saves->deleteSlot(index);
          },
      .cancelHandler = [this] { this->returnToMenu(); },
      .soundHandler = [this](const char *path) { this->playUiSound(path); },
      .isVariantUnlocked = [] { return false; },
  });
}

void TitleScene::showLogo() {
  this->transitionLayer([this] { return this->createLogoLayer(); },
                        MENU_TO_LOGO_FADE_OUT, MENU_TO_LOGO_FADE_IN);
}

void TitleScene::showMenu(float fadeOutSeconds, float fadeInSeconds) {
  this->transitionLayer([this] { return this->createMenuLayer(); },
                        fadeOutSeconds, fadeInSeconds);
}

void TitleScene::showFileSelect() {
  if (!this->getLayers().replace(
          [this] { return this->createFileSelectLayer(); }))
    this->getLayers().replace([this] { return this->createMenuLayer(); });
}

void TitleScene::returnToMenu() {
  if (!this->getLayers().replace([this] { return this->createMenuLayer(); }))
    this->getLayers().replace([this] { return this->createFileSelectLayer(); });
}

void TitleScene::transitionLayer(
    std::function<std::unique_ptr<SceneLayer>()> factory, float fadeOutSeconds,
    float fadeInSeconds) {
  if (this->transitioning)
    return;

  this->transitioning = true;
  this->transitionInputLock.emplace(this->getContext().getInputRouter().lock());
  this->screenFade->fadeTo(1.0f, fadeOutSeconds,
                           [this, factory = std::move(factory), fadeInSeconds] {
                             this->getLayers().replace(factory);
                             this->screenFade->fadeTo(
                                 0.0f, fadeInSeconds,
                                 [this] { this->finishTransition(); });
                           });
}

void TitleScene::finishTransition() {
  this->transitioning = false;
  this->transitionInputLock.reset();
}

bool TitleScene::startGame(int slot, const FileSelectSlot &selection) {
  SaveManager *saves = this->getService<SaveManager>();
  if (saves == nullptr) {
    std::fprintf(stderr, "存档服务不可用\n");
    return false;
  }

  if (this->transitioning)
    return false;

  const SaveLoadResult result = saves->load(slot);
  switch (result.status) {
  case SaveLoadStatus::Loaded:
    if (result.usedBackup)
      std::fprintf(stderr, "主存档不可用，已从备份加载\n");
    saves->getData().assistMode = selection.assistMode;
    saves->getData().variantMode = selection.variantMode;
    break;
  case SaveLoadStatus::NotFound:
    saves->startNew(slot, NewSaveSettings{
                              .playerName = selection.playerName,
                              .assistMode = selection.assistMode,
                              .variantMode = selection.variantMode,
                          });
    break;
  case SaveLoadStatus::Corrupted:
    std::fprintf(stderr, "存档已损坏，且没有可用备份\n");
    return false;
  case SaveLoadStatus::UnsupportedVersion:
    std::fprintf(stderr, "存档版本高于当前游戏，无法读取\n");
    return false;
  case SaveLoadStatus::IoError:
    std::fprintf(stderr, "读取存档失败\n");
    return false;
  }

  this->transitioning = true;
  this->transitionInputLock.emplace(this->getContext().getInputRouter().lock());
  this->screenFade->fadeTo(1.0f, TITLE_TO_GAME_FADE_OUT, [this] {
    SceneManager &scenes = this->getContext().getSceneManager();
    if (!scenes.requestChange([] { return std::make_unique<OverworldScene>(); })) {
      this->screenFade->fadeTo(0.0f, TITLE_TO_GAME_FADE_IN,
                               [this] { this->finishTransition(); });
      return;
    }

    this->fadeOutBackgroundAudio();
  });
  return true;
}

void TitleScene::playUiSound(const char *path) {
  AssetManager *assets = this->getService<AssetManager>();
  AudioManager *audio = this->getService<AudioManager>();
  if (assets == nullptr || audio == nullptr)
    return;

  AudioClip *clip = assets->get<AudioClip>(path);
  if (clip != nullptr)
    audio->play(*clip, AudioPlayOptions{.volume = UI_SFX_VOLUME});
}

void TitleScene::onUpdate(const core::FrameInfo &frame) {
  if (this->effects != nullptr)
    this->effects->update(frame.realDelta);
  if (this->foregroundEffects != nullptr)
    this->foregroundEffects->update(frame.realDelta);
}

void TitleScene::present(const core::FrameInfo &frame) {
  if (this->screenFade != nullptr)
    this->screenFade->update(frame.realDelta);

  if (this->backdrop.isOpen())
    this->getViews().front().view3D = this->backdrop.present(frame.realDelta);
}

} // namespace celeste::game

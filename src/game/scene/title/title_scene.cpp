#include "game/scene/title/title_scene.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/effect/screen_effects.h"
#include "engine/render/render_presentation.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_layer.h"
#include "engine/scene/scene_manager.h"
#include "game/effect/hires_snow.h"
#include "game/effect/snowfall.h"
#include "game/scene/scene.h"
#include "game/scene/title/logo_layer.h"
#include "game/scene/title/menu_layer.h"

#include <memory>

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
constexpr int DEFAULT_SAVE_SLOT = 0;

constexpr SceneTransitionSpec LOGO_TO_MENU_TRANSITION{0.6f, 0.3f};
constexpr SceneTransitionSpec MENU_TO_LOGO_TRANSITION{0.2f, 0.6f};
constexpr SceneTransitionSpec TITLE_TO_GAME_TRANSITION{0.3f, 0.3f};

} // namespace

TitleScene::TitleScene() = default;

TitleScene::~TitleScene() = default;

bool TitleScene::onLoad(SceneContext &context) {
  AssetManager *assets = this->getService<AssetManager>();
  if (assets == nullptr)
    return false;

  this->assets = assets;
  this->backdrop.load(context.getAssets());
  this->effects = std::make_unique<ScreenEffects>(this->getRenderSpace());
  this->snow = this->effects->add<HiresSnow>(context.getAssets());
  if (this->snow == nullptr)
    return false;

  if (this->effects->add<Snowfall>(context.getAssets()) == nullptr)
    return false;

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

  this->backdrop.close();
  this->effects.reset();
  this->snow = nullptr;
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
      },
      [this] { this->showMenu(); },
      [this](const char *path) { this->playUiSound(path); }, animateEnter);
}

std::unique_ptr<SceneLayer> TitleScene::createMenuLayer() {
  auto layer = std::make_unique<MenuLayer>(
      [this] {
        this->backdrop.open(this->getRenderSpace());
        if (this->snow != nullptr)
          this->snow->setParticleTarget(0.0f);
      },
      [this] { this->showLogo(); },
      [this](const char *path) { this->playUiSound(path); });

  layer->addItem("开始", [this] { this->startGame(); });
  layer->addItem("选项", [] {});
  layer->addItem("制作人员", [] {});
  layer->addItem("退出", [this] { this->getContext().quit(); });
  return layer;
}

void TitleScene::showLogo() {
  this->getLayers().replace([this] { return this->createLogoLayer(); },
                            MENU_TO_LOGO_TRANSITION);
}

void TitleScene::showMenu() {
  this->getLayers().replace([this] { return this->createMenuLayer(); },
                            LOGO_TO_MENU_TRANSITION);
}

void TitleScene::startGame() {
  /*
  SaveManager *saves = this->getService<SaveManager>();
  if (saves == nullptr) {
    std::fprintf(stderr, "存档服务不可用\n");
    return;
  }

  const SaveLoadResult result = saves->load(DEFAULT_SAVE_SLOT);
  switch (result.status) {
  case SaveLoadStatus::Loaded:
    if (result.usedBackup)
      std::fprintf(stderr, "主存档不可用，已从备份加载\n");
    break;
  case SaveLoadStatus::NotFound:
    saves->startNew(DEFAULT_SAVE_SLOT);
    if (!saves->save()) {
      std::fprintf(stderr, "创建存档失败\n");
      return;
    }
    break;
  case SaveLoadStatus::Corrupted:
    std::fprintf(stderr, "存档已损坏，且没有可用备份\n");
    return;
  case SaveLoadStatus::UnsupportedVersion:
    std::fprintf(stderr, "存档版本高于当前游戏，无法读取\n");
    return;
  case SaveLoadStatus::IoError:
    std::fprintf(stderr, "读取存档失败\n");
    return;
  }
  */

  RenderPresentation presentation;
  presentation.world = ViewportConfig{
      .width = 320,
      .height = 180,
      .pixelSnap = true,
      .fit = ViewportConfig::Fit::INTEGER_SCALE,
      .filter = ViewportConfig::Filter::NEAREST,
  };
  presentation.screen = ScreenCanvasConfig{
      .width = 1920,
      .height = 1080,
      .pixelSnap = true,
      .filter = ViewportConfig::Filter::LINEAR,
  };
  presentation.pipeline = RenderPipelineType::Canvas2D;

  SceneManager &scenes = this->getContext().getSceneManager();
  if (!scenes.requestChange(
          presentation, [] { return std::make_unique<GameScene>(); },
          TITLE_TO_GAME_TRANSITION))
    return;

  this->fadeOutBackgroundAudio();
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

void TitleScene::onUpdate(double dt) {
  if (this->effects != nullptr)
    this->effects->update(dt);
}

void TitleScene::present(const FrameInfo &frame, RenderViews &views) {
  if (this->backdrop.isOpen())
    views.view3D = this->backdrop.present(frame.frameDelta);
}

} // namespace celeste::game

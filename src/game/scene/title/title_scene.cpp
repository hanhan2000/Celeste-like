#include "game/scene/title/title_scene.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/scenes/scene_context.h"
#include "engine/scenes/scene_manager.h"
#include "game/scene/scene.h"
#include "game/scene/title/logo_screen.h"
#include "game/scene/title/menu_screen.h"

#include <memory>

namespace {

constexpr const char *MUSIC_PATH = "audio/music/menu/level_select.ogg";
constexpr float MUSIC_VOLUME = 0.8f;
constexpr float MUSIC_FADE_IN_SECONDS = 0.5f;
constexpr float MUSIC_FADE_OUT_SECONDS = 0.4f;

constexpr float UI_SFX_VOLUME = 1.0f;

constexpr ScreenTransitionSpec LOGO_TO_MENU_TRANSITION{0.6f, 0.3f};
constexpr ScreenTransitionSpec MENU_TO_LOGO_TRANSITION{0.2f, 0.6f};
constexpr SceneTransitionSpec TITLE_TO_GAME_TRANSITION{0.3f, 0.3f};

} // namespace

TitleScene::TitleScene() = default;

TitleScene::~TitleScene() = default;

ViewportConfig TitleScene::getViewportConfig() const {
  return ViewportConfig{
      .width = 1920,
      .height = 1080,
      .pixelSnap = true,
      .fit = ViewportConfig::Fit::CONTINUOUS,
      .filter = ViewportConfig::Filter::LINEAR,
  };
}

bool TitleScene::onLoad(SceneContext &context) {
  AssetManager *assets = this->getService<AssetManager>();
  if (assets == nullptr)
    return false;

  this->assets = assets;
  this->backdrop.open(context.getAssets(), this->getRenderSpace());
  this->screens = std::make_unique<ScreenStack>(*this, context);
  this->musicHandle = INVALID_AUDIO_HANDLE;
  return true;
}

void TitleScene::onEnter() {
  if (this->screens != nullptr)
    this->screens->push([this] { return this->createLogoScreen(); });

  AudioManager *audio = this->getService<AudioManager>();
  AudioClip *music = this->assets->get<AudioClip>(MUSIC_PATH);

  if (audio != nullptr && music != nullptr)
    this->musicHandle =
        audio->play(*music, AudioPlayOptions{
                                .volume = MUSIC_VOLUME,
                                .pitch = 1.0f,
                                .loop = true,
                                .fadeInSeconds = MUSIC_FADE_IN_SECONDS,
                            });
}

void TitleScene::onExit() {}

void TitleScene::onUnload() {
  AudioManager *audio = this->getService<AudioManager>();
  if (audio != nullptr && this->musicHandle != INVALID_AUDIO_HANDLE)
    audio->fadeOut(this->musicHandle, MUSIC_FADE_OUT_SECONDS);

  this->musicHandle = INVALID_AUDIO_HANDLE;
  this->screens.reset();
}

std::unique_ptr<Screen> TitleScene::createLogoScreen() {
  return std::make_unique<LogoScreen>(
      [this] { this->backdrop.setMode(TitleBackdropMode::Logo); },
      [this] { this->showMenu(); },
      [this](const char *path) { this->playUiSound(path); });
}

std::unique_ptr<Screen> TitleScene::createMenuScreen() {
  auto screen = std::make_unique<MenuScreen>(
      [this] { this->backdrop.setMode(TitleBackdropMode::Menu); },
      [this] { this->showLogo(); },
      [this](const char *path) { this->playUiSound(path); });

  screen->addItem("开始", [this] { this->startGame(); });
  screen->addItem("选项", [] {});
  screen->addItem("制作人员", [] {});
  screen->addItem("退出", [this] { this->getContext().quit(); });
  return screen;
}

void TitleScene::showLogo() {
  if (this->screens == nullptr)
    return;

  this->screens->replace([this] { return this->createLogoScreen(); },
                         MENU_TO_LOGO_TRANSITION);
}

void TitleScene::showMenu() {
  if (this->screens == nullptr)
    return;

  this->screens->replace([this] { return this->createMenuScreen(); },
                         LOGO_TO_MENU_TRANSITION);
}

void TitleScene::startGame() {
  SceneManager &scenes = this->getContext().getSceneManager();
  if (!scenes.requestChange([] { return std::make_unique<GameScene>(); },
                            TITLE_TO_GAME_TRANSITION))
    return;

  AudioManager *audio = this->getService<AudioManager>();
  if (audio != nullptr && this->musicHandle != INVALID_AUDIO_HANDLE)
    audio->fadeOut(this->musicHandle, MUSIC_FADE_OUT_SECONDS);

  this->musicHandle = INVALID_AUDIO_HANDLE;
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

void TitleScene::update(double dt) {
  if (this->screens != nullptr)
    this->screens->update(dt);
}

void TitleScene::present(const RenderFrame &frame) {
  this->backdrop.present(this->getRenderSpace(), frame.frameDelta);
}

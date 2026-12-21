#include "game/overworld/overworld_scene.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/effect/screen_effects.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_layer.h"
#include "engine/scene/scene_manager.h"
#include "game/effect/hires_snow.h"
#include "game/effect/screen_fade.h"
#include "game/effect/title_overlay.h"
#include "game/overworld/chapter_select_layer.h"
#include "game/save/save_data.h"
#include "game/save/save_manager.h"
#include "game/scene/scene.h"
#include "game/scene/title/title_scene.h"
#include "game/scene/ui_config.h"

#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::audio;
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

constexpr float ENTER_FADE_SECONDS = 0.3f;
constexpr float LEAVE_FADE_SECONDS = 0.3f;
constexpr float CHAPTER_ENTER_FADE_SECONDS = 1.0f;
constexpr float UI_SFX_VOLUME = 1.0f;

} // namespace

OverworldScene::OverworldScene() : Scene(makeUiViewport()) {}

OverworldScene::~OverworldScene() = default;

bool OverworldScene::onLoad(SceneContext &context) {
  AssetManager *assets = this->getService<AssetManager>();
  if (assets == nullptr)
    return false;

  this->assets = assets;
  if (!this->chapters.load(*assets))
    return false;

  WorldView view;
  view.world = &this->getRenderWorld();
  view.viewport = ViewportConfig{
      .width = 1920,
      .height = 1080,
      .pixelSnap = true,
      .fit = ViewportConfig::Fit::CONTINUOUS,
      .filter = ViewportConfig::Filter::LINEAR,
  };
  view.view2D = View2D{{0.0f, 0.0f}, {1920.0f, 1080.0f}};
  view.renderMode = ViewRenderMode::PRESENTATION;
  view.settings.render3D = true;

  ViewLayer scene3D;
  scene3D.source = ViewLayerSource::Scene3D;
  scene3D.postProcess = PostProcessConfig{
      .glowEnabled = true,
      .glowThreshold = 0.25f,
      .glowStrength = 0.45f,
  };
  view.layers.push_back(std::move(scene3D));

  ViewLayer worldCanvas;
  worldCanvas.source = ViewLayerSource::Canvas;
  worldCanvas.renderLayer = 0;
  view.layers.push_back(std::move(worldCanvas));

  this->addView(std::move(view));

  this->backdrop.load(context.getAssets());
  this->backdrop.open(this->getRenderWorld());

  this->foregroundEffects =
      std::make_unique<ScreenEffects>(this->getUiLayer().getCanvasSpace());
  this->snow = this->foregroundEffects->add<HiresSnow>(context.getAssets());
  if (this->snow == nullptr)
    return false;
  if (this->foregroundEffects->add<TitleOverlay>(context.getAssets()) ==
      nullptr)
    return false;

  this->screenFade =
      std::make_unique<ScreenFade>(this->getUiLayer().getCanvasSpace());
  this->initialIndex = this->findInitialIndex();
  return true;
}

void OverworldScene::onEnter() {
  this->getLayers().push([this] { return this->createChapterLayer(); });

  AudioManager *audio = this->getService<AudioManager>();
  if (audio != nullptr && this->assets != nullptr) {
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
      this->ambienceHandle =
          audio->play(*wind, AudioPlayOptions{
                                 .volume = WIND_VOLUME,
                                 .pitch = 1.0f,
                                 .loop = true,
                                 .fadeInSeconds = WIND_FADE_IN_SECONDS,
                             });
  }

  const std::vector<ChapterData> &list = this->chapters.getChapters();
  if (this->initialIndex >= 0 &&
      static_cast<std::size_t>(this->initialIndex) < list.size())
    this->backdrop.easeTo(
        list[static_cast<std::size_t>(this->initialIndex)].idle, 1.0f);

  if (this->screenFade != nullptr) {
    this->screenFade->snapTo(1.0f);
    this->screenFade->fadeTo(0.0f, ENTER_FADE_SECONDS);
  }
}

void OverworldScene::onExit() {}

void OverworldScene::onUnload() {
  this->fadeOutBackgroundAudio();

  this->screenFade.reset();
  this->foregroundEffects.reset();
  this->snow = nullptr;
  this->backdrop.close();
  this->musicHandle = INVALID_AUDIO_HANDLE;
  this->ambienceHandle = INVALID_AUDIO_HANDLE;
}

void OverworldScene::onUpdate(double dt) {
  if (this->foregroundEffects != nullptr)
    this->foregroundEffects->update(dt);
}

void OverworldScene::present(const core::FrameInfo &frame) {
  if (this->screenFade != nullptr)
    this->screenFade->update(frame.frameDelta);

  if (this->backdrop.isOpen())
    this->getViews().front().view3D = this->backdrop.present(frame.frameDelta);
}

int OverworldScene::findInitialIndex() {
  SaveManager *saves = this->getService<SaveManager>();
  std::string mapKey = DEFAULT_MAP_ID;
  if (saves != nullptr && saves->isActive()) {
    const SaveData &save = saves->getData();
    mapKey = save.currentSession ? save.currentSession->mapKey : save.lastArea;
  }

  int index = this->chapters.indexOfMapKey(mapKey);
  if (index >= 0)
    return index;

  index = this->chapters.indexOfMapKey(DEFAULT_MAP_ID);
  return index >= 0 ? index : 0;
}

bool OverworldScene::isMapAvailable(const std::string &mapKey) const {
  if (this->assets == nullptr || mapKey.empty())
    return false;

  const std::filesystem::path mapPath =
      std::filesystem::path(this->assets->getRoot()) / "map" /
      (mapKey + ".bin");
  return std::filesystem::exists(mapPath);
}

bool OverworldScene::isAreaUnlocked(int areaId) {
  const ChapterData *chapter = this->chapters.findById(areaId);
  if (chapter == nullptr)
    return false;
  if (!this->isMapAvailable(chapter->mapKey))
    return false;

  SaveManager *saves = this->getService<SaveManager>();
  if (saves == nullptr || !saves->isActive())
    return false;
  return saves->getData().unlockedMaps.contains(chapter->mapKey);
}

std::unique_ptr<SceneLayer> OverworldScene::createChapterLayer() {
  ChapterSelectCallbacks callbacks;
  callbacks.isUnlocked = [this](int areaId) {
    return this->isAreaUnlocked(areaId);
  };
  callbacks.getStats = [this](int index) {
    ChapterPanelStats stats;
    const std::vector<ChapterData> &list = this->chapters.getChapters();
    if (index < 0 || static_cast<std::size_t>(index) >= list.size())
      return stats;

    SaveManager *saves = this->getService<SaveManager>();
    if (saves == nullptr || !saves->isActive())
      return stats;

    const std::string &mapKey = list[static_cast<std::size_t>(index)].mapKey;
    const SaveData &save = saves->getData();
    const auto it = save.maps.find(mapKey);
    if (it == save.maps.end())
      return stats;

    stats.deaths = it->second.deaths;
    stats.playTimeSeconds = it->second.playTimeSeconds;
    stats.completed = it->second.completed;
    return stats;
  };
  callbacks.areaSelected = [this](int index) { this->onAreaSelected(index); };
  callbacks.panelOpened = [this](int index) { this->onPanelOpened(index); };
  callbacks.panelClosed = [this](int index) { this->onPanelClosed(index); };
  callbacks.enterChapter = [this](int index) {
    return this->enterChapter(index);
  };
  callbacks.backToTitle = [this] { return this->returnToTitle(); };
  callbacks.playSound = [this](const char *path) { this->playUiSound(path); };

  return std::make_unique<ChapterSelectLayer>(this->chapters.getChapters(),
                                              std::move(callbacks),
                                              this->initialIndex);
}

void OverworldScene::onAreaSelected(int index) {
  if (this->transitioning)
    return;

  const std::vector<ChapterData> &list = this->chapters.getChapters();
  if (index < 0 || static_cast<std::size_t>(index) >= list.size())
    return;
  this->backdrop.easeTo(list[static_cast<std::size_t>(index)].idle);
}

void OverworldScene::onPanelOpened(int index) {
  if (this->transitioning)
    return;

  const std::vector<ChapterData> &list = this->chapters.getChapters();
  if (index < 0 || static_cast<std::size_t>(index) >= list.size())
    return;
  this->backdrop.easeTo(list[static_cast<std::size_t>(index)].select);
}

void OverworldScene::onPanelClosed(int index) {
  if (this->transitioning)
    return;

  const std::vector<ChapterData> &list = this->chapters.getChapters();
  if (index < 0 || static_cast<std::size_t>(index) >= list.size())
    return;
  this->backdrop.easeTo(list[static_cast<std::size_t>(index)].idle);
}

bool OverworldScene::enterChapter(int index) {
  if (this->transitioning)
    return false;

  const std::vector<ChapterData> &list = this->chapters.getChapters();
  if (index < 0 || static_cast<std::size_t>(index) >= list.size())
    return false;

  const ChapterData &chapter = list[static_cast<std::size_t>(index)];
  if (!this->isAreaUnlocked(chapter.id))
    return false;

  SaveManager *saves = this->getService<SaveManager>();
  if (saves == nullptr || !saves->startAreaSession(chapter.mapKey))
    return false;

  this->transitioning = true;
  this->backdrop.easeTo(chapter.zoom, CHAPTER_ENTER_FADE_SECONDS);
  if (this->screenFade != nullptr) {
    this->screenFade->fadeTo(
        1.0f, CHAPTER_ENTER_FADE_SECONDS,
        [this] {
          SceneManager &scenes = this->getContext().getSceneManager();
          if (!scenes.requestChange([] { return std::make_unique<GameScene>(); })) {
            this->transitioning = false;
            if (this->screenFade != nullptr)
              this->screenFade->fadeTo(0.0f, LEAVE_FADE_SECONDS);
            return;
          }
          this->fadeOutBackgroundAudio();
        });
  }
  return true;
}

bool OverworldScene::returnToTitle() {
  if (this->transitioning)
    return false;

  this->transitioning = true;
  if (this->screenFade != nullptr) {
    this->screenFade->fadeTo(
        1.0f, LEAVE_FADE_SECONDS,
        [this] {
          SceneManager &scenes = this->getContext().getSceneManager();
          if (!scenes.requestChange([] { return std::make_unique<TitleScene>(); })) {
            this->transitioning = false;
            if (this->screenFade != nullptr)
              this->screenFade->fadeTo(0.0f, ENTER_FADE_SECONDS);
            return;
          }
          this->fadeOutBackgroundAudio();
        });
  }
  return true;
}

void OverworldScene::playUiSound(const char *path) {
  if (this->assets == nullptr || path == nullptr)
    return;

  AudioManager *audio = this->getService<AudioManager>();
  if (audio == nullptr)
    return;

  AudioClip *clip = this->assets->get<AudioClip>(path);
  if (clip != nullptr)
    audio->play(*clip, AudioPlayOptions{.volume = UI_SFX_VOLUME});
}

void OverworldScene::fadeOutBackgroundAudio() {
  AudioManager *audio = this->getService<AudioManager>();
  if (audio != nullptr) {
    if (this->musicHandle != INVALID_AUDIO_HANDLE)
      audio->fadeOut(this->musicHandle, MUSIC_FADE_OUT_SECONDS);
    if (this->ambienceHandle != INVALID_AUDIO_HANDLE)
      audio->fadeOut(this->ambienceHandle, WIND_FADE_OUT_SECONDS);
  }

  this->musicHandle = INVALID_AUDIO_HANDLE;
  this->ambienceHandle = INVALID_AUDIO_HANDLE;
}

} // namespace celeste::game

#include "game/scene/overworld/overworld_scene.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/effect/screen_effects.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_layer.h"
#include "engine/scene/scene_manager.h"
#include "game/audio/audio_director.h"
#include "game/audio/audio_tracks.h"
#include "game/effect/hires_snow.h"
#include "game/effect/screen_fade.h"
#include "game/effect/snowfall.h"
#include "game/effect/title_overlay.h"
#include "game/map/map_service.h"
#include "game/map/chapter_catalog.h"
#include "game/scene/overworld/chapter_select/chapter_select_layer.h"
#include "game/save/save.h"
#include "game/save/save_data.h"
#include "game/save/save_manager.h"
#include "game/scene/game/game_scene.h"
#include "game/scene/intro/intro_vignette_scene.h"
#include "game/scene/overworld/file_select/file_select_layer.h"
#include "game/scene/overworld/title/logo_layer.h"
#include "game/scene/overworld/title/menu_layer.h"
#include "game/ui/ui_config.h"

#include <cstdio>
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

constexpr float ENTER_FADE_SECONDS = 0.3f;
constexpr float LEAVE_FADE_SECONDS = 0.3f;
constexpr float CHAPTER_ENTER_FADE_SECONDS = 1.0f;
constexpr float AREA_ENTER_FADE_SECONDS = 0.5f;
constexpr float NEW_GAME_IDLE_WAIT = 0.3f;
constexpr float NEW_GAME_ZOOM_SECONDS = 1.0f;
constexpr float NEW_GAME_ZOOM_WAIT = 0.4f;
constexpr float NEW_GAME_WIPE_SECONDS = 0.5f;
constexpr float UI_SFX_VOLUME = 1.0f;

// 原版 OuiTitleScreen.MountainTarget：标题画面的固定机位。
const MountainPose TITLE_CAMERA{math::Vec3{0.0f, 12.0f, 24.0f},
                                math::Vec3{0.0f, 7.0f, 0.0f}};

} // namespace

OverworldScene::OverworldScene(StartStage startStage)
    : Scene(makeUiViewport()), startStage(startStage) {}

OverworldScene::~OverworldScene() = default;

bool OverworldScene::onLoad(SceneContext &context) {
  AssetManager *assets = this->getService<AssetManager>();
  if (assets == nullptr)
    return false;

  this->assets = assets;
  this->maps = this->getService<MapService>();
  if (this->maps == nullptr)
    return false;
  if (!FileSelectLayer::preload(context.getAssets()))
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

  RenderGroup sceneGroup;
  sceneGroup.presentation.renderMode = ViewRenderMode::PRESENTATION;
  sceneGroup.presentation.pixelSnap = true;
  sceneGroup.presentation.filter = ViewportConfig::Filter::LINEAR;

  ViewLayer scene3D;
  scene3D.source = ViewLayerSource::Scene3D;
  scene3D.postProcess = PostProcessConfig{
      .glowEnabled = true,
      .glowThreshold = 0.25f,
      .glowStrength = 0.45f,
  };
  sceneGroup.layers.push_back(std::move(scene3D));

  ViewLayer worldCanvas;
  worldCanvas.source = ViewLayerSource::Canvas;
  worldCanvas.renderLayer = 0;
  sceneGroup.layers.push_back(std::move(worldCanvas));
  view.groups.push_back(std::move(sceneGroup));

  this->addView(std::move(view));

  this->backdrop.load(context.getAssets());
  this->backdrop.open(this->getRenderWorld());

  this->effects = std::make_unique<ScreenEffects>(this->getCanvasSpace());
  this->snowfall = this->effects->add<Snowfall>(context.getAssets());
  if (this->snowfall == nullptr)
    return false;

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
  // 原版 HiresSnow 只在标题界面显示；菜单、选档、选章用环绕山体的雪。
  this->snow->setParticleTarget(this->startStage == StartStage::Title ? 1.0f
                                                                      : 0.0f);
  this->initialIndex = this->findInitialIndex();
  return true;
}

void OverworldScene::onEnter() {
  this->stage = this->startStage == StartStage::Title ? Stage::Title
                                                      : Stage::ChapterSelect;
  if (this->stage == Stage::Title) {
    this->backdrop.snapTo(TITLE_CAMERA);
    this->getLayers().push([this] { return this->createLogoLayer(false); });
  } else
    this->getLayers().push([this] { return this->createChapterLayer(); });

  this->startBackgroundAudio();

  if (this->stage != Stage::ChapterSelect)
    return;

  const std::vector<ChapterData> &list = this->maps->getChapters();
  if (this->initialIndex >= 0 &&
      static_cast<std::size_t>(this->initialIndex) < list.size()) {
    const ChapterData &chapter =
        list[static_cast<std::size_t>(this->initialIndex)];
    this->backdrop.easeTo(chapter.idle, 1.0f);
    this->backdrop.setState(chapter.mountainState);
  }

  if (this->screenFade != nullptr) {
    this->screenFade->snapTo(1.0f);
    this->screenFade->fadeTo(0.0f, ENTER_FADE_SECONDS);
  }
}

void OverworldScene::onExit() {}

void OverworldScene::onUnload() {
  this->screenFade.reset();
  this->foregroundEffects.reset();
  this->effects.reset();
  this->snow = nullptr;
  this->snowfall = nullptr;
  this->fileSelectLayer = nullptr;
  this->backdrop.close();
}

void OverworldScene::onUpdate(const core::FrameInfo &frame) {
  const double rawDelta = frame.realDelta;

  if (this->screenFade != nullptr)
    this->screenFade->update(frame.realDelta);

  if (this->effects != nullptr)
    this->effects->update(rawDelta);
  if (this->foregroundEffects != nullptr)
    this->foregroundEffects->update(rawDelta);

  const float delta = frame.realDelta;
  if (this->newGamePhase == NewGamePhase::CameraIdle) {
    if (this->backdrop.isAnimating()) {
      this->newGameTimer = 0.0f;
      return;
    }

    this->newGameTimer += delta;
    if (this->newGameTimer < NEW_GAME_IDLE_WAIT)
      return;

    const std::vector<ChapterData> &list = this->maps->getChapters();
    if (list.empty())
      return;

    this->newGamePhase = NewGamePhase::CameraZoom;
    this->newGameTimer = 0.0f;
    this->backdrop.easeTo(list.front().zoom, NEW_GAME_ZOOM_SECONDS);
    return;
  }

  if (this->newGamePhase == NewGamePhase::CameraZoom) {
    this->newGameTimer += delta;
    if (this->newGameTimer < NEW_GAME_ZOOM_WAIT)
      return;

    this->newGamePhase = NewGamePhase::None;
    if (this->screenFade != nullptr)
      this->screenFade->fadeTo(1.0f, NEW_GAME_WIPE_SECONDS,
                               [this] { this->requestGameScene(true); });
  }
}

void OverworldScene::present(const core::FrameInfo &frame) {
  if (this->backdrop.isOpen())
    this->getViews().front().view3D = this->backdrop.present(frame.realDelta);
}

int OverworldScene::findInitialIndex() {
  SaveManager *saves = this->getService<SaveManager>();
  Save *save = saves != nullptr ? saves->getActive() : nullptr;
  std::string mapKey = DEFAULT_MAP_ID;
  if (save != nullptr)
    mapKey = save->getProgress().getCurrentAreaKey();

  const std::vector<ChapterData> &list = this->maps->getChapters();
  int index = this->maps->indexOfMapKey(mapKey);
  if (index < 0)
    index = this->maps->indexOfMapKey(DEFAULT_MAP_ID);
  if (index < 0)
    index = 0;
  if (list.empty() || index >= static_cast<int>(list.size()))
    return -1;
  if (this->isAreaUnlocked(list[static_cast<std::size_t>(index)].id))
    return index;

  for (int i = index - 1; i >= 0; i--) {
    if (this->isAreaUnlocked(list[static_cast<std::size_t>(i)].id))
      return i;
  }
  for (int i = index + 1; i < static_cast<int>(list.size()); i++) {
    if (this->isAreaUnlocked(list[static_cast<std::size_t>(i)].id))
      return i;
  }
  return index;
}

bool OverworldScene::isMapAvailable(const std::string &mapKey) const {
  return this->maps != nullptr && this->maps->isAvailable(mapKey);
}

bool OverworldScene::isAreaUnlocked(int areaId) {
  const ChapterData *chapter = this->maps->findById(areaId);
  if (chapter == nullptr)
    return false;
  if (!this->isMapAvailable(chapter->mapKey))
    return false;

  SaveManager *saves = this->getService<SaveManager>();
  Save *save = saves != nullptr ? saves->getActive() : nullptr;
  if (save == nullptr)
    return false;
  if (save->getProgress().isAreaUnlocked(chapter->mapKey))
    return true;

  const std::vector<ChapterData> &list = this->maps->getChapters();
  const int index = this->maps->indexOfMapKey(chapter->mapKey);
  if (index <= 0 ||
      !save->getProgress()
           .getAreaProgress(list.at(static_cast<std::size_t>(index - 1)).mapKey)
           .completed)
    return false;

  save->getProgress().unlockArea(chapter->mapKey);
  return true;
}

bool OverworldScene::isFirstChapterCompleted() {
  SaveManager *saves = this->getService<SaveManager>();
  Save *save = saves != nullptr ? saves->getActive() : nullptr;
  if (save == nullptr)
    return false;

  const std::vector<ChapterData> &list = this->maps->getChapters();
  if (list.empty())
    return false;

  return save->getProgress().getAreaProgress(list.front().mapKey).completed;
}

std::unique_ptr<SceneLayer> OverworldScene::createLogoLayer(bool animateEnter) {
  return std::make_unique<LogoLayer>(
      [] {}, [this] { this->onLogoConfirm(); },
      [this](const char *path) { this->playUiSound(path); },
      [this] { this->showMenu(); }, animateEnter);
}

std::unique_ptr<SceneLayer> OverworldScene::createMenuLayer() {
  auto layer = std::make_unique<MenuLayer>(
      [] {}, [this] { this->showTitle(); },
      [this](const char *path) { this->playUiSound(path); });

  layer->addItem("开始", [this] { this->showFileSelect(); });
  layer->addItem("选项", [] {});
  layer->addItem("制作人员", [] {});
  layer->addItem("退出", [this] { this->getContext().quit(); });
  return layer;
}

std::unique_ptr<SceneLayer> OverworldScene::createFileSelectLayer() {
  SaveManager *saves = this->getService<SaveManager>();

  return std::make_unique<FileSelectLayer>(FileSelectCallbacks{
      .loadSlot =
          [this, saves](int index) {
            FileSelectSlot slot;
            if (saves == nullptr)
              return slot;

            const SaveSlotSummary result = saves->inspectSlot(index);
            if (result.state == SaveSlotState::Empty)
              return slot;

            if (result.state != SaveSlotState::Valid) {
              slot.status = FileSelectSlot::Status::Corrupted;
              return slot;
            }

            slot.status = FileSelectSlot::Status::Ready;
            slot.playerName = result.playerName;
            slot.areaName = this->maps->getAreaName(result.areaKey);
            slot.deaths = result.totalDeaths;
            slot.playTimeSeconds = result.totalPlayTimeSeconds;
            slot.assistMode = result.assistMode;
            slot.variantMode = result.variantMode;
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
      .cancelHandler = [this] { this->showMenu(); },
      .soundHandler = [this](const char *path) { this->playUiSound(path); },
      .isVariantUnlocked = [] { return false; },
  });
}

std::unique_ptr<SceneLayer> OverworldScene::createChapterLayer() {
  ChapterSelectCallbacks callbacks;
  callbacks.isUnlocked = [this](int areaId) {
    return this->isAreaUnlocked(areaId);
  };
  callbacks.getStats = [this](int index) {
    ChapterPanelStats stats;
    const std::vector<ChapterData> &list = this->maps->getChapters();
    if (index < 0 || static_cast<std::size_t>(index) >= list.size())
      return stats;

    SaveManager *saves = this->getService<SaveManager>();
    Save *save = saves != nullptr ? saves->getActive() : nullptr;
    if (save == nullptr)
      return stats;

    const SaveAreaProgress area = save->getProgress().getAreaProgress(
        list[static_cast<std::size_t>(index)].mapKey);
    stats.deaths = area.deaths;
    stats.playTimeSeconds = area.playTimeSeconds;
    stats.completed = area.completed;
    return stats;
  };
  callbacks.markerScreenPosition = [this](int index, float &x, float &y) {
    const std::vector<ChapterData> &list = this->maps->getChapters();
    if (index < 0 || static_cast<std::size_t>(index) >= list.size())
      return false;
    return this->backdrop.projectToScreen(
        list[static_cast<std::size_t>(index)].cursor, x, y);
  };
  callbacks.isCameraIdle = [this] { return !this->backdrop.isAnimating(); };
  callbacks.areaSelected = [this](int index) { this->onAreaSelected(index); };
  callbacks.panelOpened = [this](int index) { this->onPanelOpened(index); };
  callbacks.panelClosed = [this](int index) { this->onPanelClosed(index); };
  callbacks.enterChapter = [this](int index) {
    return this->enterChapter(index);
  };
  callbacks.backToTitle = [this] { return this->returnToTitle(); };
  callbacks.exitFinished = [this](ChapterSelectLayer *layer) {
    if (this->stage != Stage::Menu)
      return;
    this->getLayers().remove(layer);
  };
  callbacks.playSound = [this](const char *path) { this->playUiSound(path); };

  return std::make_unique<ChapterSelectLayer>(this->maps->getChapters(),
                                              std::move(callbacks),
                                              this->initialIndex);
}

void OverworldScene::showTitle() {
  if (this->stage == Stage::Title)
    return;

  this->stage = Stage::Title;
  if (this->snow != nullptr)
    this->snow->setParticleTarget(1.0f);
  this->backdrop.easeTo(TITLE_CAMERA, 2.0f);
  this->getLayers().replace([this] { return this->createLogoLayer(true); });
}

void OverworldScene::showMenu() {
  this->stage = Stage::Menu;
  this->fileSelectLayer = nullptr;
  this->getLayers().replace([this] { return this->createMenuLayer(); });
}

void OverworldScene::onLogoConfirm() {
  if (this->snow != nullptr)
    this->snow->setParticleTarget(0.0f);
  // 原版 OuiTitleScreen.Leave：标志淡出开始时镜头就进入绕山旋转。
  this->backdrop.orbitAroundCenter();
  this->backdrop.setState(0);
}

void OverworldScene::showFileSelect() {
  this->stage = Stage::FileSelect;
  const bool replaced = this->getLayers().replace([this] {
    auto layer = this->createFileSelectLayer();
    this->fileSelectLayer = static_cast<FileSelectLayer *>(layer.get());
    return layer;
  });
  if (replaced)
    return;

  this->fileSelectLayer = nullptr;
  this->showMenu();
}

void OverworldScene::leaveFileSelectLeft() {
  FileSelectLayer *layer = this->fileSelectLayer;
  if (layer == nullptr)
    return;

  layer->leave(FileSelectLayer::LeaveDirection::Left, [this, layer] {
    if (this->fileSelectLayer == layer)
      this->fileSelectLayer = nullptr;
    this->getLayers().remove(layer);
  });
}

bool OverworldScene::startGame(int slot, const FileSelectSlot &selection) {
  if (this->transitioning)
    return false;

  SaveManager *saves = this->getService<SaveManager>();
  if (saves == nullptr) {
    std::fprintf(stderr, "存档服务不可用\n");
    return false;
  }

  const SaveSlotSummary result = saves->openSlot(slot);
  Save *save = nullptr;
  switch (result.state) {
  case SaveSlotState::Valid:
    if (result.usedBackup)
      std::fprintf(stderr, "主存档不可用，已从备份加载\n");
    save = saves->getActive();
    if (save == nullptr)
      return false;
    save->applySettings(SaveSettings{
        .assistMode = selection.assistMode,
        .variantMode = selection.variantMode,
    });
    break;
  case SaveSlotState::Empty:
    save = saves->createSlot(slot, NewSaveSettings{
                                      .playerName = selection.playerName,
                                      .assistMode = selection.assistMode,
                                      .variantMode = selection.variantMode,
                                  });
    if (save == nullptr) {
      std::fprintf(stderr, "创建存档失败\n");
      return false;
    }
    break;
  case SaveSlotState::Corrupted:
    std::fprintf(stderr, "存档已损坏，且没有可用备份\n");
    return false;
  case SaveSlotState::UnsupportedVersion:
    std::fprintf(stderr, "存档版本高于当前游戏，无法读取\n");
    return false;
  case SaveSlotState::IoError:
    std::fprintf(stderr, "读取存档失败\n");
    return false;
  }

  // 原版 OuiFileSelectSlot.OnContinueSelected：存档还在关卡里就直接淡入关卡。
  // 已完成章节遗留的 inArea 会话（旧存档）不恢复，回章节选择。
  if (save->getProgress().canResumeArea()) {
    this->transitioning = true;
    this->stopBackgroundAudio();
    if (this->screenFade != nullptr)
      this->screenFade->fadeTo(1.0f, AREA_ENTER_FADE_SECONDS,
                               [this] { this->requestGameScene(false); });
    return true;
  }

  // 第 0 章已通关：清空会话后进入章节选择。
  if (this->isFirstChapterCompleted()) {
    save->getProgress().discardSession();
    return this->beginChapterSelect();
  }

  // 新游戏：镜头到第 0 章再拉近，直接进入序章。
  return this->beginNewGame();
}

bool OverworldScene::beginChapterSelect() {
  const std::vector<ChapterData> &list = this->maps->getChapters();
  if (list.empty())
    return false;

  this->initialIndex = this->findInitialIndex();
  if (this->initialIndex >= 0 &&
      static_cast<std::size_t>(this->initialIndex) < list.size()) {
    const ChapterData &chapter =
        list[static_cast<std::size_t>(this->initialIndex)];
    this->backdrop.easeTo(chapter.idle);
    this->backdrop.setState(chapter.mountainState);
  }

  this->stage = Stage::ChapterSelect;
  this->leaveFileSelectLeft();
  return this->getLayers().push([this] {
    return this->createChapterLayer();
  });
}

bool OverworldScene::beginNewGame() {
  const std::vector<ChapterData> &list = this->maps->getChapters();
  SaveManager *saves = this->getService<SaveManager>();
  Save *save = saves != nullptr ? saves->getActive() : nullptr;
  if (list.empty() || save == nullptr)
    return false;

  const ChapterData &chapter = list.front();
  if (!save->getProgress().enterArea(chapter.mapKey))
    return false;

  this->stopBackgroundAudio();
  this->initialIndex = 0;
  this->leaveFileSelectLeft();
  this->backdrop.setState(chapter.mountainState);
  this->backdrop.easeTo(chapter.idle);
  this->newGamePhase = NewGamePhase::CameraIdle;
  this->newGameTimer = 0.0f;
  return true;
}

void OverworldScene::onAreaSelected(int index) {
  if (this->transitioning)
    return;

  const std::vector<ChapterData> &list = this->maps->getChapters();
  if (index < 0 || static_cast<std::size_t>(index) >= list.size())
    return;
  const ChapterData &chapter = list[static_cast<std::size_t>(index)];
  this->backdrop.easeTo(chapter.idle);
  this->backdrop.setState(chapter.mountainState);
}

void OverworldScene::onPanelOpened(int index) {
  if (this->transitioning)
    return;

  const std::vector<ChapterData> &list = this->maps->getChapters();
  if (index < 0 || static_cast<std::size_t>(index) >= list.size())
    return;
  this->backdrop.easeTo(list[static_cast<std::size_t>(index)].select);
}

void OverworldScene::onPanelClosed(int index) {
  if (this->transitioning)
    return;

  const std::vector<ChapterData> &list = this->maps->getChapters();
  if (index < 0 || static_cast<std::size_t>(index) >= list.size())
    return;
  this->backdrop.easeTo(list[static_cast<std::size_t>(index)].idle);
}

bool OverworldScene::enterChapter(int index) {
  if (this->transitioning)
    return false;

  const std::vector<ChapterData> &list = this->maps->getChapters();
  if (index < 0 || static_cast<std::size_t>(index) >= list.size())
    return false;

  const ChapterData &chapter = list[static_cast<std::size_t>(index)];
  if (!this->isAreaUnlocked(chapter.id))
    return false;

  SaveManager *saves = this->getService<SaveManager>();
  Save *save = saves != nullptr ? saves->getActive() : nullptr;
  if (save == nullptr || !save->getProgress().enterArea(chapter.mapKey))
    return false;

  this->transitioning = true;
  this->stopBackgroundAudio();
  this->backdrop.easeTo(chapter.zoom, CHAPTER_ENTER_FADE_SECONDS);
  const bool playIntroVignette = chapter.id == 0;
  if (this->screenFade != nullptr)
    this->screenFade->fadeTo(
        1.0f, CHAPTER_ENTER_FADE_SECONDS,
        [this, playIntroVignette] {
          this->requestGameScene(playIntroVignette);
        });
  return true;
}

bool OverworldScene::requestGameScene(bool withIntroVignette) {
  SceneManager &scenes = this->getContext().getSceneManager();
  const bool requested =
      withIntroVignette
          ? scenes.requestChange(
                [] { return std::make_unique<IntroVignetteScene>(); })
          : scenes.requestChange([] { return std::make_unique<GameScene>(); });
  if (!requested) {
    this->transitioning = false;
    this->startBackgroundAudio();
    if (this->screenFade != nullptr)
      this->screenFade->fadeTo(0.0f, LEAVE_FADE_SECONDS);
    return false;
  }

  return true;
}

bool OverworldScene::returnToTitle() {
  if (this->transitioning || this->stage == Stage::Menu)
    return false;

  this->stage = Stage::Menu;
  this->backdrop.orbitAroundCenter();
  this->backdrop.setState(0);
  this->getLayers().push([this] { return this->createMenuLayer(); });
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
    audio->play(*clip, AudioPlayOptions{
                           .volume = UI_SFX_VOLUME,
                           .group = AudioGroup::Ui,
                       });
}

void OverworldScene::startBackgroundAudio() {
  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio == nullptr)
    return;

  audio->setMusic(MUSIC_MENU, MUSIC_VOLUME, MENU_FADE_IN_SECONDS,
                  TRACK_FADE_OUT_SECONDS);
  audio->setAmbience(AMBIENCE_WORLD, AMBIENCE_VOLUME, MENU_FADE_IN_SECONDS,
                     TRACK_FADE_OUT_SECONDS);
}

void OverworldScene::stopBackgroundAudio() {
  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio == nullptr)
    return;

  audio->stopMusic(TRACK_FADE_OUT_SECONDS);
  audio->stopAmbience(TRACK_FADE_OUT_SECONDS);
}

} // namespace celeste::game

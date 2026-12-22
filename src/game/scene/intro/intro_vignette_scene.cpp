#include "game/scene/intro/intro_vignette_scene.h"

#if __has_include("game/scene/title/title_scene.h")
#include "game/scene/title/title_scene.h"
#endif

#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/core/easing.h"
#include "engine/effect/screen_effects.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/input/mapping.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/color.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_manager.h"
#include "game/asset/dialogue_asset.h"
#include "game/audio/audio_director.h"
#include "game/audio/audio_tracks.h"
#include "game/effect/hires_snow.h"
#include "game/effect/title_overlay.h"
#include "game/overworld/overworld_scene.h"
#include "game/save/save.h"
#include "game/save/save_data.h"
#include "game/save/save_manager.h"
#include "game/scene/scene.h"
#include "game/scene/ui_config.h"
#include "game/scene/ui_draw.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <variant>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::audio;
using namespace celeste::core;
using namespace celeste::effect;
using namespace celeste::input;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *FONT_PATH = "fonts/chinese.json";
constexpr const char *MENU_FONT_PATH = "fonts/chinese_outline.json";
constexpr const char *DIALOGUE_PATH = "dialogue/prologue.json";
constexpr const char *DIALOGUE_KEY = "CH0_INTRO";
constexpr const char *SFX_PATH = "audio/sfx/intro_vignette.ogg";
constexpr const char *PAUSE_SOUND_PATH = "audio/sfx/ui/pause.ogg";
constexpr const char *UNPAUSE_SOUND_PATH = "audio/sfx/ui/unpause.ogg";
constexpr const char *ROLL_UP_SOUND_PATH = "audio/sfx/ui/roll_up.ogg";
constexpr const char *ROLL_DOWN_SOUND_PATH = "audio/sfx/ui/roll_down.ogg";
constexpr const char *SELECT_SOUND_PATH = "audio/sfx/ui/button_select.ogg";
constexpr const char *PLAYER_NAME_TOKEN = "{+MADELINE}";
constexpr std::array<const char *, 3> MENU_LABELS = {"继续", "跳过", "退出"};

constexpr float SCREEN_WIDTH = 1920.0f;
constexpr float SCREEN_HEIGHT = 1080.0f;
constexpr float SFX_VOLUME = 1.0f;
constexpr float UI_SFX_VOLUME = 1.0f;
// 原版 IntroVignette.SFXDuration：音频播完自动进入关卡。
constexpr float VIGNETTE_DURATION = 18.683f;
// 原版只在 16.683s 之前允许按 ESC 打开跳过菜单。
constexpr float MENU_LATEST_TIME = 16.683f;
constexpr float TEXT_START_DELAY = 3.0f;
constexpr float TEXT_FADE_IN_DURATION = 1.0f;
constexpr float TEXT_HOLD_DURATION = 2.5f;
constexpr float TEXT_FADE_OUT_DURATION = 1.0f;
constexpr float TEXT_PAGE_GAP = 0.5f;
constexpr float TEXT_PAGE_DURATION = TEXT_FADE_IN_DURATION +
                                      TEXT_HOLD_DURATION +
                                      TEXT_FADE_OUT_DURATION + TEXT_PAGE_GAP;
constexpr float TEXT_RISE_DISTANCE = 8.0f;
constexpr float WIPE_DURATION = 0.5f;
constexpr float PAUSE_FADE_SPEED = 8.0f;
constexpr float BACKGROUND_FADE_TARGET = 0.6f;
constexpr float BACKGROUND_FADE_SPEED = 3.0f;
constexpr float BACKGROUND_ALPHA_SCALE = 0.7f;
constexpr float MENU_ITEM_SPACING = 4.0f;
constexpr float MENU_FLASH_INTERVAL = 0.1f;
constexpr float SELECTION_WIGGLE_DURATION = 0.25f;
constexpr float SELECTION_WIGGLE_FREQUENCY = 3.0f;
constexpr float SELECTION_WIGGLE_HEIGHT = 8.0f;
constexpr std::uint32_t TEXT_COLOR_HEX = 0xD3D3D3;

constexpr int BACKDROP_LAYER = 0;
constexpr int OVERLAY_LAYER = 3;

const Color HIGHLIGHT_COLOR_A = Color::fromHex(0x84FF54);
const Color HIGHLIGHT_COLOR_B = Color::fromHex(0xFCFF59);

std::uint32_t decodeUtf8(const std::string &text, std::size_t &index) {
  const unsigned char first = static_cast<unsigned char>(text[index++]);
  if (first < 0x80)
    return first;

  int continuation = 0;
  std::uint32_t codepoint = 0;
  if ((first & 0xE0) == 0xC0) {
    continuation = 1;
    codepoint = first & 0x1F;
  } else if ((first & 0xF0) == 0xE0) {
    continuation = 2;
    codepoint = first & 0x0F;
  } else if ((first & 0xF8) == 0xF0) {
    continuation = 3;
    codepoint = first & 0x07;
  } else
    return 0xFFFD;

  for (int i = 0; i < continuation && index < text.size(); i++) {
    const unsigned char next = static_cast<unsigned char>(text[index++]);
    if ((next & 0xC0) != 0x80)
      return 0xFFFD;

    codepoint = (codepoint << 6) | (next & 0x3F);
  }
  return codepoint;
}

std::string substitutePlayerName(std::string text, const std::string &name) {
  std::size_t position = 0;
  while ((position = text.find(PLAYER_NAME_TOKEN, position)) !=
         std::string::npos) {
    text.replace(position, std::char_traits<char>::length(PLAYER_NAME_TOKEN),
                 name);
    position += name.size();
  }
  return text;
}

} // namespace

class IntroVignetteScene::Backdrop : public CanvasItem {
public:
  Backdrop() {
    this->setTopLevel(true);
    this->setLayer(BACKDROP_LAYER);
  }

  void draw(Canvas2D &canvas) override {
    const View2D &view = canvas.getView();
    canvas.drawRect(0.0f, 0.0f, view.size.getX(), view.size.getY(),
                    Color::fromHex(0x000000), 0);
  }
};

class IntroVignetteScene::Overlay : public CanvasItem {
private:
  const IntroVignetteScene &owner;

public:
  explicit Overlay(const IntroVignetteScene &owner) : owner(owner) {
    this->setTopLevel(true);
    this->setLayer(OVERLAY_LAYER);
  }

  void draw(Canvas2D &canvas) override { this->owner.drawOverlay(canvas); }
};

IntroVignetteScene::IntroVignetteScene() : Scene(makeUiViewport()) {}

IntroVignetteScene::~IntroVignetteScene() = default;

bool IntroVignetteScene::onLoad(SceneContext &context) {
  this->font = context.getAssets().load<BitmapFont>(FONT_PATH);
  if (this->font == nullptr)
    return false;

  this->menuFont = context.getAssets().load<BitmapFont>(MENU_FONT_PATH);
  if (this->menuFont == nullptr)
    return false;

  this->sfxClip = context.getAssets().load<AudioClip>(SFX_PATH);
  this->uiSounds.pause = context.getAssets().load<AudioClip>(PAUSE_SOUND_PATH);
  this->uiSounds.unpause =
      context.getAssets().load<AudioClip>(UNPAUSE_SOUND_PATH);
  this->uiSounds.rollUp =
      context.getAssets().load<AudioClip>(ROLL_UP_SOUND_PATH);
  this->uiSounds.rollDown =
      context.getAssets().load<AudioClip>(ROLL_DOWN_SOUND_PATH);
  this->uiSounds.select =
      context.getAssets().load<AudioClip>(SELECT_SOUND_PATH);

  AudioManager *audio = this->getService<AudioManager>();
  if (audio != nullptr && this->sfxClip != nullptr)
    audio->preload(*this->sfxClip);

  SaveManager *saves = this->getService<SaveManager>();
  Save *save = saves != nullptr ? saves->getActive() : nullptr;
  std::string playerName = DEFAULT_PLAYER_NAME;
  if (save != nullptr) {
    const std::string &savedName = save->getPlayerName();
    if (!savedName.empty())
      playerName = savedName;
  }

  DialogueAsset *dialogue =
      context.getAssets().load<DialogueAsset>(DIALOGUE_PATH);
  const DialogueScript *intro =
      dialogue != nullptr ? dialogue->get(DIALOGUE_KEY) : nullptr;
  if (intro != nullptr) {
    for (const DialogueEntry &entry : intro->entries) {
      const auto *line = std::get_if<DialogueLine>(&entry);
      if (line == nullptr)
        continue;
      this->lines.push_back(substitutePlayerName(line->text, playerName));
    }
  }
  if (this->lines.empty()) {
    this->lines = {"就是这样，" + playerName + "。", "只需呼吸。",
                   "为什么你这么紧张？"};
  }

  this->pageCharacterCounts.clear();
  for (const std::string &line : this->lines) {
    std::size_t count = 0;
    std::size_t index = 0;
    while (index < line.size()) {
      decodeUtf8(line, index);
      count++;
    }
    this->pageCharacterCounts.push_back(count);
  }

  this->backdrop = std::make_unique<Backdrop>();
  this->backdrop->attach(this->getUiLayer().getCanvasSpace());

  this->effects =
      std::make_unique<ScreenEffects>(this->getUiLayer().getCanvasSpace());
  if (this->effects->add<HiresSnow>(context.getAssets()) == nullptr)
    return false;
  if (this->effects->add<TitleOverlay>(context.getAssets()) == nullptr)
    return false;

  this->overlay = std::make_unique<Overlay>(*this);
  this->overlay->attach(this->getUiLayer().getCanvasSpace());

  Action up;
  up.set(ActionType::PRESS, [this] { this->handleUp(); });

  Action down;
  down.set(ActionType::PRESS, [this] { this->handleDown(); });

  Action confirm;
  confirm.set(ActionType::PRESS, [this] { this->handleConfirm(); });

  Action cancel;
  cancel.set(ActionType::PRESS, [this] { this->handleCancel(); });

  InputMapping &mapping = context.getInput().getMapping();
  mapping.bind(KeyCode::KEY_UP, up);
  mapping.bind(KeyCode::KEY_DOWN, down);
  mapping.bind(KeyCode::KEY_ENTER, confirm);
  mapping.bind(KeyCode::KEY_C, confirm);
  mapping.bind(KeyCode::KEY_ESCAPE, cancel);
  mapping.bind(KeyCode::KEY_X, cancel);
  return true;
}

void IntroVignetteScene::onEnter() {
  this->timer = 0.0f;
  this->menuTime = 0.0f;
  this->pauseFade = 0.0f;
  this->backgroundFade = 0.0f;
  this->wipeElapsed = 0.0f;
  this->menuSelection = 0;
  this->menuOpen = false;
  this->exiting = false;
  this->wipeToGame = false;
  this->selectionWiggle = animation::Wiggler{};

  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio != nullptr) {
    audio->stopMusic(TRACK_FADE_OUT_SECONDS);
    audio->stopAmbience(TRACK_FADE_OUT_SECONDS);
  }

  this->startSound();
}

void IntroVignetteScene::onExit() {}

void IntroVignetteScene::onUnload() {
  this->stopSound();
  this->overlay.reset();
  this->effects.reset();
  this->backdrop.reset();
  this->sfxClip = nullptr;
  this->uiSounds = UiSounds{};
  this->font = nullptr;
  this->menuFont = nullptr;
}

void IntroVignetteScene::onUpdate(const core::FrameInfo &frame) {
  const float seconds = frame.realDelta;

  if (!this->menuOpen && this->effects != nullptr)
    this->effects->update(seconds);

  if (this->menuOpen) {
    this->menuTime += seconds;
    this->selectionWiggle.update(seconds);
  } else if (!this->exiting) {
    this->timer += seconds;
    if (this->timer >= VIGNETTE_DURATION)
      this->startGame();
  }

  if (this->exiting) {
    this->wipeElapsed += seconds;
    if (this->wipeElapsed >= WIPE_DURATION)
      this->requestScene(this->wipeToGame);
  }

  const float pauseStep = PAUSE_FADE_SPEED * seconds;
  this->pauseFade += std::clamp((this->menuOpen ? 1.0f : 0.0f) - this->pauseFade,
                                -pauseStep, pauseStep);

  const float backgroundStep = BACKGROUND_FADE_SPEED * seconds;
  this->backgroundFade +=
      std::clamp((this->menuOpen ? BACKGROUND_FADE_TARGET : 0.0f) -
                     this->backgroundFade,
                 -backgroundStep, backgroundStep);
}

void IntroVignetteScene::present(const core::FrameInfo &) {}

void IntroVignetteScene::startSound() {
  if (this->sfxClip == nullptr)
    return;

  AudioManager *audio = this->getService<AudioManager>();
  if (audio == nullptr)
    return;

  this->sfxHandle =
      audio->play(*this->sfxClip, AudioPlayOptions{.volume = SFX_VOLUME});
}

void IntroVignetteScene::stopSound() {
  AudioManager *audio = this->getService<AudioManager>();
  if (audio != nullptr && this->sfxHandle != INVALID_AUDIO_HANDLE)
    audio->stop(this->sfxHandle);

  this->sfxHandle = INVALID_AUDIO_HANDLE;
}

void IntroVignetteScene::playSound(AudioClip *clip) {
  if (clip == nullptr)
    return;

  AudioManager *audio = this->getService<AudioManager>();
  if (audio != nullptr)
    audio->play(*clip, AudioPlayOptions{
                           .volume = UI_SFX_VOLUME,
                           .group = AudioGroup::Ui,
                       });
}

void IntroVignetteScene::openMenu() {
  if (this->menuOpen || this->exiting)
    return;

  this->menuOpen = true;
  this->menuSelection = 0;
  this->menuTime = 0.0f;
  this->selectionWiggle = animation::Wiggler{};
  this->selectionWiggle.configure(SELECTION_WIGGLE_DURATION,
                                  SELECTION_WIGGLE_FREQUENCY);
  this->playSound(this->uiSounds.pause);

  AudioManager *audio = this->getService<AudioManager>();
  if (audio != nullptr && this->sfxHandle != INVALID_AUDIO_HANDLE)
    audio->pause(this->sfxHandle);
}

void IntroVignetteScene::closeMenu() {
  if (!this->menuOpen)
    return;

  this->menuOpen = false;
  this->playSound(this->uiSounds.unpause);

  AudioManager *audio = this->getService<AudioManager>();
  if (audio != nullptr && this->sfxHandle != INVALID_AUDIO_HANDLE)
    audio->resume(this->sfxHandle);
}

void IntroVignetteScene::handleUp() {
  if (!this->menuOpen || this->exiting)
    return;

  this->menuSelection =
      (this->menuSelection + static_cast<int>(MENU_LABELS.size()) - 1) %
      static_cast<int>(MENU_LABELS.size());
  this->selectionWiggle.start();
  this->playSound(this->uiSounds.rollUp);
}

void IntroVignetteScene::handleDown() {
  if (!this->menuOpen || this->exiting)
    return;

  this->menuSelection =
      (this->menuSelection + 1) % static_cast<int>(MENU_LABELS.size());
  this->selectionWiggle.start();
  this->playSound(this->uiSounds.rollDown);
}

void IntroVignetteScene::handleConfirm() {
  if (!this->menuOpen || this->exiting)
    return;

  this->playSound(this->uiSounds.select);

  if (this->menuSelection == 0)
    this->closeMenu();
  else if (this->menuSelection == 1)
    this->startGame();
  else
    this->quitToOverworld();
}

void IntroVignetteScene::handleCancel() {
  if (this->exiting)
    return;

  if (this->menuOpen) {
    this->closeMenu();
    return;
  }

  if (this->timer < MENU_LATEST_TIME)
    this->openMenu();
}

void IntroVignetteScene::startGame() { this->beginExit(true); }

void IntroVignetteScene::quitToOverworld() { this->beginExit(false); }

void IntroVignetteScene::beginExit(bool toGame) {
  if (this->exiting)
    return;

  this->exiting = true;
  this->wipeToGame = toGame;
  this->wipeElapsed = 0.0f;
  this->menuOpen = false;
  this->stopSound();
}

void IntroVignetteScene::requestScene(bool toGame) {
  SceneManager &scenes = this->getContext().getSceneManager();
  if (toGame) {
    if (scenes.requestChange([] { return std::make_unique<GameScene>(); }))
      return;
  } else {
    SaveManager *saves = this->getService<SaveManager>();
    Save *save = saves != nullptr ? saves->getActive() : nullptr;
    bool prologueCompleted = false;
    if (save != nullptr) {
      SaveProgress &progress = save->getProgress();
      prologueCompleted = progress.getAreaProgress(DEFAULT_MAP_ID).completed;
      // 原版直到 LevelLoader 才写入 CurrentSession；退出过场回到地图/标题时
      // 不应留下 inArea 会话，否则选档会直接恢复关卡。
      progress.discardSession();
      if (!saves->save())
        std::fprintf(stderr, "保存进度失败\n");
    }

#if __has_include("game/scene/title/title_scene.h")
    // 兼容尚未合入的 Overworld 标题重构：独立标题场景存在时走旧布局。
    const bool requested =
        scenes.requestChange([prologueCompleted]() -> std::unique_ptr<scene::Scene> {
          if (prologueCompleted)
            return std::make_unique<OverworldScene>();
          return std::make_unique<TitleScene>();
        });
#else
    // 原版 IntroVignette.ReturnToMap：序章已完成回章节选择，否则回标题。
    const bool requested =
        scenes.requestChange([prologueCompleted]() -> std::unique_ptr<scene::Scene> {
          return std::make_unique<OverworldScene>(
              prologueCompleted ? OverworldScene::StartStage::ChapterSelect
                                : OverworldScene::StartStage::Title);
        });
#endif
    if (requested)
      return;
  }

  this->exiting = false;
  this->wipeElapsed = 0.0f;
}

void IntroVignetteScene::drawOverlay(Canvas2D &canvas) const {
  const View2D &view = canvas.getView();
  if (this->backgroundFade > 0.0f)
    canvas.drawRect(
        0.0f, 0.0f, view.size.getX(), view.size.getY(),
        Color::fromHex(0x000000,
                       this->backgroundFade * BACKGROUND_ALPHA_SCALE),
        0);

  this->drawText(canvas);
  this->drawMenu(canvas);
  this->drawWipe(canvas);
}

void IntroVignetteScene::drawText(Canvas2D &canvas) const {
  if (this->font == nullptr || this->lines.empty() ||
      this->timer < TEXT_START_DELAY)
    return;

  const float textTime = this->timer - TEXT_START_DELAY;
  const std::size_t page =
      static_cast<std::size_t>(textTime / TEXT_PAGE_DURATION);
  if (page >= this->lines.size())
    return;

  const std::size_t characters = this->pageCharacterCounts[page];
  if (characters == 0)
    return;

  const float pageTime =
      textTime - static_cast<float>(page) * TEXT_PAGE_DURATION;
  const float fadeOutStart = TEXT_FADE_IN_DURATION + TEXT_HOLD_DURATION;
  if (pageTime >= fadeOutStart + TEXT_FADE_OUT_DURATION)
    return;

  float pageAlpha = 1.0f;
  if (pageTime > fadeOutStart)
    pageAlpha = std::clamp(
        1.0f - (pageTime - fadeOutStart) / TEXT_FADE_OUT_DURATION, 0.0f,
        1.0f);

  const float wipe = this->wipeAlpha();
  if (this->exiting && wipe > 0.0f)
    pageAlpha = std::min(pageAlpha, 1.0f - wipe);
  if (pageAlpha <= 0.0f)
    return;

  const std::string &line = this->lines[page];
  const float lineHeight = this->font->getLineHeight();
  const float left = (SCREEN_WIDTH - canvas.measureString(*this->font, line)) *
                     0.5f;
  const float penY = (SCREEN_HEIGHT - lineHeight) * 0.5f;
  const float baseAlpha = pageAlpha * (1.0f - this->pauseFade);
  const float characterCount = static_cast<float>(characters);
  std::size_t charIndex = 0;
  float penX = left;

  std::size_t index = 0;
  while (index < line.size()) {
    const std::uint32_t codepoint = decodeUtf8(line, index);
    const float charStart =
        static_cast<float>(charIndex) / characterCount * TEXT_FADE_IN_DURATION;
    const float charAlpha = std::clamp(
        (pageTime - charStart) * characterCount / TEXT_FADE_IN_DURATION, 0.0f,
        1.0f);
    const BitmapFont::Glyph *glyph = this->font->getGlyph(codepoint);
    if (glyph != nullptr) {
      const float alpha = baseAlpha * charAlpha;
      if (alpha > 0.0f) {
        const float rise = -TEXT_RISE_DISTANCE * (1.0f - charAlpha);
        canvas.draw(glyph->subtexture, penX, penY + rise,
                    Color::fromHex(TEXT_COLOR_HEX, alpha), 0);
      }
      penX += glyph->advance;
    }
    charIndex++;
  }
}

void IntroVignetteScene::drawMenu(Canvas2D &canvas) const {
  if (!this->menuOpen || this->menuFont == nullptr)
    return;

  const float lineHeight = this->menuFont->getLineHeight();
  const float totalHeight =
      lineHeight * static_cast<float>(MENU_LABELS.size()) +
      MENU_ITEM_SPACING * static_cast<float>(MENU_LABELS.size() - 1);
  const float top = (SCREEN_HEIGHT - totalHeight) * 0.5f;
  const bool alternate =
      static_cast<int>(this->menuTime / MENU_FLASH_INTERVAL) % 2 == 0;
  const Color highlight = alternate ? HIGHLIGHT_COLOR_A : HIGHLIGHT_COLOR_B;

  for (std::size_t i = 0; i < MENU_LABELS.size(); i++) {
    const float centerY =
        top + (lineHeight + MENU_ITEM_SPACING) * static_cast<float>(i) +
        lineHeight * 0.5f;
    const float wiggle =
        static_cast<int>(i) == this->menuSelection
            ? this->selectionWiggle.getValue() * SELECTION_WIGGLE_HEIGHT
            : 0.0f;
    const Color color = static_cast<int>(i) == this->menuSelection
                            ? highlight
                            : Color::WHITE;
    drawTextCentered(canvas, *this->menuFont, MENU_LABELS[i],
                     SCREEN_WIDTH * 0.5f, centerY + wiggle, 1.0f, color);
  }
}

void IntroVignetteScene::drawWipe(Canvas2D &canvas) const {
  const float alpha = this->wipeAlpha();
  if (alpha <= 0.0f)
    return;

  const View2D &view = canvas.getView();
  canvas.drawRect(0.0f, 0.0f, view.size.getX(), view.size.getY(),
                  Color::fromHex(0x000000, alpha), 0);
}

float IntroVignetteScene::wipeAlpha() const {
  if (!this->exiting)
    return 0.0f;

  const float progress =
      std::clamp(this->wipeElapsed / WIPE_DURATION, 0.0f, 1.0f);
  return Easing::cubicOut(progress);
}

} // namespace celeste::game

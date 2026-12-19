#include "game/scene/title_scene.h"

#include "engine/asset/asset.h"
#include "engine/asset/bitmap_font.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/engine.h"
#include "engine/input/action.h"
#include "engine/input/controller.h"
#include "game/asset/texture_atlas.h"
#include "game/scene/scene.h"

#include <memory>

namespace {

constexpr float VIEW_WIDTH = 1920.0f;
constexpr float VIEW_HEIGHT = 1080.0f;

constexpr float MENU_X = 120.0f;
constexpr float MENU_Y = 560.0f;
constexpr float MENU_LINE_GAP = 16.0f;

constexpr const char *MUSIC_PATH = "audio/music/menu/level_select.ogg";
constexpr float MUSIC_VOLUME = 0.8f;
constexpr float MUSIC_FADE_IN_SECONDS = 0.5f;
constexpr float MUSIC_FADE_OUT_SECONDS = 0.4f;

constexpr int BACKGROUND_DEPTH = 2;
constexpr int LOGO_DEPTH = 1;
constexpr int MENU_DEPTH = 0;

const Color BACKGROUND_COLOR = Color{0.05f, 0.10f, 0.18f, 1.0f};
const Color MENU_COLOR = Color{0.55f, 0.60f, 0.70f, 1.0f};
const Color SELECTED_COLOR = Color::WHITE;

} // namespace

TitleScene::TitleScene() {
  this->addService<TextureAtlas>("atlases/Gui0/index.json");

  this->menu.addItem("开始", [this] {
    AudioManager *audio = this->getService<AudioManager>();

    if (audio != nullptr) {
      audio->fadeOut(this->musicHandle, MUSIC_FADE_OUT_SECONDS);
      this->musicHandle = INVALID_AUDIO_HANDLE;
    }

    this->getEngine().changeScene(std::make_unique<GameScene>());
  });
  this->menu.addItem("选项", [] {});
  this->menu.addItem("制作人员", [] {});
  this->menu.addItem("退出", [this] { this->getEngine().quit(); });
}

ViewportConfig TitleScene::getViewportConfig() const {
  return ViewportConfig{
      .width = 1920,
      .height = 1080,
      .useRenderTarget = true,
      .pixelSnap = true,
      .fit = ViewportConfig::Fit::CONTINUOUS,
      .filter = ViewportConfig::Filter::LINEAR,
  };
}

void TitleScene::open() {
  AssetManager *assets = this->getService<AssetManager>();
  InputController *input = this->getService<InputController>();
  TextureAtlas *atlas = this->getService<TextureAtlas>();

  if (assets == nullptr || input == nullptr || atlas == nullptr)
    return;

  this->logo = atlas->get("logo");
  this->menuFont = assets->get<BitmapFont>("fonts/chinese.json");

  this->musicHandle = INVALID_AUDIO_HANDLE;

  AudioManager *audio = this->getService<AudioManager>();
  AudioClip *music = assets->get<AudioClip>(MUSIC_PATH);

  if (audio != nullptr && music != nullptr)
    this->musicHandle =
        audio->play(*music, AudioPlayOptions{
                                .volume = MUSIC_VOLUME,
                                .pitch = 1.0f,
                                .loop = true,
                                .fadeInSeconds = MUSIC_FADE_IN_SECONDS,
                            });

  Action up;
  up.set(ActionType::PRESS, [this] { this->menu.moveUp(); });

  Action down;
  down.set(ActionType::PRESS, [this] { this->menu.moveDown(); });

  Action confirm;
  confirm.set(ActionType::PRESS, [this] { this->menu.confirm(); });

  input->getMapping().bind(KeyCode::KEY_UP, up);
  input->getMapping().bind(KeyCode::KEY_DOWN, down);
  input->getMapping().bind(KeyCode::KEY_ENTER, confirm);
}

void TitleScene::update(double) {}

void TitleScene::present(const RenderFrame &) {}

void TitleScene::render(Paint &paint) {
  paint.drawRect(0.0f, 0.0f, VIEW_WIDTH, VIEW_HEIGHT, BACKGROUND_COLOR,
                 BACKGROUND_DEPTH);

  if (this->logo != nullptr)
    paint.draw(*this->logo, 0.0f, 0.0f, Color::WHITE, LOGO_DEPTH);

  if (this->menuFont == nullptr)
    return;

  const std::vector<Menu::Item> &items = this->menu.getItems();
  const std::size_t selected = this->menu.getSelectedIndex();
  const float step = this->menuFont->getLineHeight() + MENU_LINE_GAP;

  for (std::size_t i = 0; i < items.size(); i++) {
    const Color color = i == selected ? SELECTED_COLOR : MENU_COLOR;

    paint.drawString(*this->menuFont, items[i].label, MENU_X,
                     MENU_Y + static_cast<float>(i) * step, color, MENU_DEPTH);
  }
}

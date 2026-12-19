#include "game/scene/title_scene.h"

#include "engine/asset/asset.h"
#include "engine/asset/bitmap_font.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/engine.h"
#include "engine/input/action.h"
#include "engine/input/controller.h"
#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/material.h"
#include "engine/render/mesh.h"
#include "engine/render/render_space.h"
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

constexpr const char *MOUNTAIN_MESH_PATH = "models/mountain.obj";
constexpr const char *MOUNTAIN_MATERIAL_PATH = "materials/mountain.json";

const Vec3 MOUNTAIN_LIGHT_DIRECTION{-0.35f, -0.75f, -0.55f};
const Vec3 MOUNTAIN_LIGHT_COLOR{0.95f, 0.97f, 1.0f};
const Vec3 MOUNTAIN_AMBIENT_LIGHT{0.28f, 0.32f, 0.42f};

constexpr int LOGO_DEPTH = 1;
constexpr int MENU_DEPTH = 0;

const Color MENU_COLOR = Color{0.55f, 0.60f, 0.70f, 1.0f};
const Color SELECTED_COLOR = Color::WHITE;

} // namespace

class TitleCanvasItem : public CanvasItem {
private:
  TitleScene &scene;

public:
  explicit TitleCanvasItem(TitleScene &scene) : scene(scene) {}

  void draw(Canvas2D &canvas) override {
    if (this->scene.logo != nullptr)
      canvas.draw(*this->scene.logo, 0.0f, 0.0f, Color::WHITE, LOGO_DEPTH);

    if (this->scene.menuFont == nullptr)
      return;

    const std::vector<Menu::Item> &items = this->scene.menu.getItems();
    const std::size_t selected = this->scene.menu.getSelectedIndex();
    const float step = this->scene.menuFont->getLineHeight() + MENU_LINE_GAP;

    for (std::size_t i = 0; i < items.size(); i++) {
      const Color color = i == selected ? SELECTED_COLOR : MENU_COLOR;

      canvas.drawString(*this->scene.menuFont, items[i].label, MENU_X,
                        MENU_Y + static_cast<float>(i) * step, color,
                        MENU_DEPTH);
    }
  }
};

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

void TitleScene::open() {
  AssetManager *assets = this->getService<AssetManager>();
  InputController *input = this->getService<InputController>();
  TextureAtlas *atlas = this->getService<TextureAtlas>();

  if (assets == nullptr || input == nullptr || atlas == nullptr)
    return;

  this->logo = atlas->get("logo");
  this->menuFont = assets->get<BitmapFont>("fonts/chinese.json");

  this->canvasItem = std::make_unique<TitleCanvasItem>(*this);
  this->canvasItem->attach(this->getRenderSpace());

  Mesh *mountainMesh = assets->get<Mesh>(MOUNTAIN_MESH_PATH);
  Material *mountainMaterial =
      assets->get<Material>(MOUNTAIN_MATERIAL_PATH);

  if (mountainMesh != nullptr && mountainMaterial != nullptr) {
    this->mountainInstance.setMesh(mountainMesh);
    this->mountainInstance.setMaterial(mountainMaterial);
    this->mountainInstance.setCastShadow(false);
    this->mountainInstance.attach(this->getRenderSpace());
  }

  this->mountainCamera.startOrbit();

  this->mountainLight.setDirection(MOUNTAIN_LIGHT_DIRECTION);
  this->mountainLight.setColor(MOUNTAIN_LIGHT_COLOR);
  this->mountainLight.attach(this->getRenderSpace());

  this->getRenderSpace().setAmbientLight(MOUNTAIN_AMBIENT_LIGHT);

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

void TitleScene::present(const RenderFrame &frame) {
  this->mountainCamera.update(frame.frameDelta);

  this->getRenderSpace().setView3D(
      this->mountainCamera.getView(VIEW_WIDTH / VIEW_HEIGHT));
}

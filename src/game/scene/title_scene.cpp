#include "game/scene/title_scene.h"

#include "engine/animation/easing.h"
#include "engine/asset/asset.h"
#include "engine/asset/bitmap_font.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/engine.h"
#include "engine/input/action.h"
#include "engine/input/controller.h"
#include "engine/math/quat.h"
#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/material.h"
#include "engine/render/mesh.h"
#include "engine/render/render_space.h"
#include "game/asset/texture_atlas.h"
#include "game/scene/scene.h"

#include <algorithm>
#include <cmath>
#include <memory>

namespace {

constexpr float VIEW_WIDTH = 1920.0f;
constexpr float VIEW_HEIGHT = 1080.0f;

constexpr float MENU_START_CENTER_X = 320.0f;
constexpr float MENU_START_TOP_Y = 160.0f;
constexpr float MENU_START_LABEL_GAP = 48.0f;
constexpr float MENU_START_LABEL_SCALE = 1.5f;
constexpr float MENU_START_LABEL_MAX_WIDTH = 256.0f;
constexpr float MENU_SMALL_ICON_X = 180.0f;
constexpr float MENU_SMALL_LABEL_OFFSET_X = 84.0f;
constexpr float MENU_ICON_SIZE = 64.0f;
constexpr float MENU_SMALL_HEIGHT_SCALE = 1.25f;

constexpr const char *MUSIC_PATH = "audio/music/menu/level_select.ogg";
constexpr float MUSIC_VOLUME = 0.8f;
constexpr float MUSIC_FADE_IN_SECONDS = 0.5f;
constexpr float MUSIC_FADE_OUT_SECONDS = 0.4f;

constexpr const char *MOUNTAIN_MESH_PATH = "models/mountain.obj";
constexpr const char *MOUNTAIN_MATERIAL_PATH = "materials/mountain.json";

constexpr const char *MOUNTAIN_WALL_MESH_PATH = "models/mountain_wall.obj";

constexpr const char *SKYBOX_MESH_PATH = "models/skybox.obj";
constexpr const char *SKYBOX_MATERIAL_PATH = "materials/skybox.json";

constexpr const char *BUILDINGS_MESH_PATH = "models/buildings.obj";
constexpr const char *BUILDINGS_MATERIAL_PATH = "materials/buildings.json";

constexpr const char *FOG_FAR_MESH_PATH = "models/fog_far.obj";
constexpr const char *FOG_FAR_MATERIAL_PATH = "materials/fog_far.json";
constexpr const char *FOG_NEAR_MESH_PATH = "models/fog_near.obj";
constexpr const char *FOG_NEAR_MATERIAL_PATH = "materials/fog_near.json";

constexpr float SKYBOX_Y_OFFSET = 5.0f;
constexpr float SKYBOX_Y_SCALE = 1.1f;
constexpr float FOG_ROTATE_SPEED = 0.01f;

constexpr const char *ROLL_UP_SOUND_PATH = "audio/sfx/ui/roll_up.ogg";
constexpr const char *ROLL_DOWN_SOUND_PATH = "audio/sfx/ui/roll_down.ogg";
constexpr const char *BUTTON_SELECT_SOUND_PATH =
    "audio/sfx/ui/button_select.ogg";
constexpr const char *BUTTON_CLIMB_SOUND_PATH =
    "audio/sfx/ui/button_climb.ogg";
constexpr const char *WHOOSH_LIST_OUT_SOUND_PATH =
    "audio/sfx/ui/whoosh_list_out.ogg";

constexpr float UI_SFX_VOLUME = 1.0f;
constexpr float SELECTION_SLIDE_DISTANCE = 32.0f;
constexpr float SELECTION_WIGGLE_HEIGHT = 8.0f;
constexpr float START_CONFIRM_BOUNCE_HEIGHT = 40.0f;
constexpr float SELECTION_EASE_SPEED = 6.0f;
constexpr float SELECTION_FLASH_INTERVAL = 0.1f;
constexpr float WIGGLE_DURATION = 0.25f;
constexpr float WIGGLE_FREQUENCY = 4.0f;
constexpr float CONFIRM_BOUNCE_DURATION = 0.4f;
constexpr float CONFIRM_BOUNCE_FREQUENCY = 2.0f;
constexpr float CONFIRM_ROTATE_DURATION = 0.3f;
constexpr float CONFIRM_ROTATE_FREQUENCY = 6.0f;
constexpr float START_CONFIRM_ROTATION_DEGREES = 10.0f;
constexpr float START_CONFIRM_DELAY = 0.4f;
constexpr float MENU_CONFIRM_DELAY = 0.2f;

constexpr int MENU_DEPTH = 0;

const Color SELECTED_COLOR_A = Color::fromHex(0x84FF54);
const Color SELECTED_COLOR_B = Color::fromHex(0xFCFF59);

} // namespace

class TitleCanvasItem : public CanvasItem {
private:
  TitleScene &scene;

public:
  explicit TitleCanvasItem(TitleScene &scene) : scene(scene) {}

  void draw(Canvas2D &canvas) override {
    const std::vector<Menu::Item> &items = this->scene.menu.getItems();
    BitmapFont *font = this->scene.menuFont;
    if (font == nullptr || items.empty() ||
        this->scene.menuAnimations.size() < items.size())
      return;

    const std::size_t selected = this->scene.menu.getSelectedIndex();
    const Color selectedColor = this->scene.selectionFlashAlternate
                                    ? SELECTED_COLOR_B
                                    : SELECTED_COLOR_A;
    const float lineHeight = font->getLineHeight();
    const Subtexture *startIcon = this->scene.menuIcons[0];
    const TitleScene::MenuAnimation &startAnimation =
        this->scene.menuAnimations[0];
    const float startBounce =
        startAnimation.wiggle.getValue() * SELECTION_WIGGLE_HEIGHT;
    const float startConfirmBounce =
        std::abs(startAnimation.bigBounce.getValue() *
                 START_CONFIRM_BOUNCE_HEIGHT);
    float startIconHeight = 0.0f;

    if (startIcon != nullptr) {
      startIconHeight = startIcon->getSourceHeight();
      const float startIconY = MENU_START_TOP_Y - startConfirmBounce +
                               (startAnimation.confirmed ? 0.0f : startBounce);
      const float startRotation =
          startAnimation.rotate.getValue() * START_CONFIRM_ROTATION_DEGREES *
          0.01745329252f;
      const float startIconCenterX =
          MENU_START_CENTER_X + std::sin(startRotation) * startIconHeight * 0.5f;
      const float startIconCenterY =
          startIconY + startIconHeight -
          std::cos(startRotation) * startIconHeight * 0.5f;
      canvas.drawRotated(*startIcon, startIconCenterX, startIconCenterY,
                         startRotation, Color::WHITE, MENU_DEPTH);
    }

    const float startLabelRestCenterY =
        MENU_START_TOP_Y + startIconHeight + MENU_START_LABEL_GAP;
    const float startLabelCenterY = startLabelRestCenterY + startBounce;
    const float startLabelWidth = canvas.measureString(*font, items[0].label);
    float startLabelScale = MENU_START_LABEL_SCALE;
    if (startLabelWidth * startLabelScale > MENU_START_LABEL_MAX_WIDTH)
      startLabelScale = MENU_START_LABEL_MAX_WIDTH / startLabelWidth;

    canvas.push(MENU_START_CENTER_X - startLabelWidth * startLabelScale * 0.5f,
                startLabelCenterY - lineHeight * startLabelScale * 0.5f,
                startLabelScale, startLabelScale);
    canvas.drawString(*font, items[0].label, 0.0f, 0.0f,
                      selected == 0 ? selectedColor : Color::WHITE, MENU_DEPTH);
    canvas.pop();

    const float firstSmallPositionY = startLabelRestCenterY + lineHeight;
    const float smallStep = lineHeight * MENU_SMALL_HEIGHT_SCALE;

    for (std::size_t i = 1;
         i < items.size() && i < this->scene.menuIcons.size(); i++) {
      const TitleScene::MenuAnimation &animation =
          this->scene.menuAnimations[i];
      const Color color = i == selected ? selectedColor : Color::WHITE;
      const float positionY =
          firstSmallPositionY + static_cast<float>(i - 1) * smallStep;
      const float offsetX = Easing::cubicInOut(animation.selectionEase) *
                            SELECTION_SLIDE_DISTANCE;
      const float wiggleY =
          animation.wiggle.getValue() * SELECTION_WIGGLE_HEIGHT;
      const Subtexture *icon = this->scene.menuIcons[i];

      if (icon != nullptr) {
        const float iconScale = MENU_ICON_SIZE / icon->getSourceWidth();
        const float iconAnchorY = positionY + lineHeight * 0.5f + wiggleY;

        canvas.push(MENU_SMALL_ICON_X + offsetX,
                    iconAnchorY - icon->getSourceHeight() * 0.5f * iconScale,
                    iconScale, iconScale);
        canvas.draw(*icon, 0.0f, 0.0f, Color::WHITE, MENU_DEPTH);
        canvas.pop();
      }

      canvas.drawString(*font, items[i].label,
                        MENU_SMALL_ICON_X + MENU_SMALL_LABEL_OFFSET_X + offsetX,
                        positionY + wiggleY, color, MENU_DEPTH);
    }
  }
};

TitleScene::TitleScene() {
  this->addService<TextureAtlas>("atlases/Menu/index.json");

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

  this->menuAnimations.resize(this->menu.getItems().size());
  for (MenuAnimation &animation : this->menuAnimations)
    animation.wiggle.configure(WIGGLE_DURATION, WIGGLE_FREQUENCY);
  if (!this->menuAnimations.empty())
    this->menuAnimations[0].bigBounce.configure(CONFIRM_BOUNCE_DURATION,
                                                CONFIRM_BOUNCE_FREQUENCY);
  if (!this->menuAnimations.empty())
    this->menuAnimations[0].rotate.configure(CONFIRM_ROTATE_DURATION,
                                             CONFIRM_ROTATE_FREQUENCY);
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

  this->menuIcons = {
      atlas->get("menu/start"),
      atlas->get("menu/options"),
      atlas->get("menu/credits"),
      atlas->get("menu/exit"),
  };
  this->menuFont = assets->get<BitmapFont>("fonts/chinese_outline.json");

  this->canvasItem = std::make_unique<TitleCanvasItem>(*this);
  this->canvasItem->attach(this->getRenderSpace());

  auto mount = [this, assets](MeshInstance &instance, const char *meshPath,
                              const char *materialPath) {
    Mesh *mesh = assets->get<Mesh>(meshPath);
    Material *material = assets->get<Material>(materialPath);
    if (mesh == nullptr || material == nullptr)
      return;

    instance.setMesh(mesh);
    instance.setMaterial(material);
    instance.setCastShadow(false);
    instance.attach(this->getRenderSpace());
  };

  mount(this->mountainInstance, MOUNTAIN_MESH_PATH, MOUNTAIN_MATERIAL_PATH);
  mount(this->mountainWallInstance, MOUNTAIN_WALL_MESH_PATH,
        MOUNTAIN_MATERIAL_PATH);
  mount(this->skyboxInstance, SKYBOX_MESH_PATH, SKYBOX_MATERIAL_PATH);
  mount(this->buildingsInstance, BUILDINGS_MESH_PATH, BUILDINGS_MATERIAL_PATH);
  mount(this->fogFarInstance, FOG_FAR_MESH_PATH, FOG_FAR_MATERIAL_PATH);
  mount(this->fogNearInstance, FOG_NEAR_MESH_PATH, FOG_NEAR_MATERIAL_PATH);

  this->mountainCamera.startOrbit();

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
  up.set(ActionType::PRESS, [this] { this->moveSelection(-1); });

  Action down;
  down.set(ActionType::PRESS, [this] { this->moveSelection(1); });

  Action confirm;
  confirm.set(ActionType::PRESS, [this] { this->confirmSelection(); });

  input->getMapping().bind(KeyCode::KEY_UP, up);
  input->getMapping().bind(KeyCode::KEY_DOWN, down);
  input->getMapping().bind(KeyCode::KEY_ENTER, confirm);
}

void TitleScene::moveSelection(int direction) {
  if (this->pendingConfirm || this->menu.getItems().empty())
    return;

  const std::size_t previous = this->menu.getSelectedIndex();
  if (direction < 0)
    this->menu.moveUp();
  else
    this->menu.moveDown();

  const std::size_t selected = this->menu.getSelectedIndex();
  if (selected == previous)
    return;

  this->playUiSound(direction < 0 ? ROLL_UP_SOUND_PATH : ROLL_DOWN_SOUND_PATH);
  this->menuAnimations[selected].wiggle.start();
}

void TitleScene::confirmSelection() {
  if (this->pendingConfirm || this->menu.getItems().empty())
    return;

  const std::size_t selected = this->menu.getSelectedIndex();
  MenuAnimation &animation = this->menuAnimations[selected];
  this->pendingConfirm = true;
  this->confirmDelay =
      selected == 0 ? START_CONFIRM_DELAY : MENU_CONFIRM_DELAY;

  if (selected != 0) {
    this->playUiSound(BUTTON_SELECT_SOUND_PATH);
    return;
  }

  this->playUiSound(WHOOSH_LIST_OUT_SOUND_PATH);
  this->playUiSound(BUTTON_CLIMB_SOUND_PATH);
  animation.confirmed = true;
  animation.wiggle.start();
  animation.bigBounce.start();
  animation.rotate.start();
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
  if (!this->pendingConfirm)
    return;

  this->confirmDelay -= static_cast<float>(dt);
  if (this->confirmDelay > 0.0f)
    return;

  this->pendingConfirm = false;
  this->menu.confirm();
}

void TitleScene::present(const RenderFrame &frame) {
  this->selectionFlashTime += frame.frameDelta;
  while (this->selectionFlashTime >= SELECTION_FLASH_INTERVAL) {
    this->selectionFlashTime -= SELECTION_FLASH_INTERVAL;
    this->selectionFlashAlternate = !this->selectionFlashAlternate;
  }

  const std::size_t selected = this->menu.getSelectedIndex();
  for (std::size_t i = 0; i < this->menuAnimations.size(); i++) {
    MenuAnimation &animation = this->menuAnimations[i];
    const float target = i == selected ? 1.0f : 0.0f;
    const float step = SELECTION_EASE_SPEED * frame.frameDelta;
    if (animation.selectionEase < target)
      animation.selectionEase =
          std::min(target, animation.selectionEase + step);
    else if (animation.selectionEase > target)
      animation.selectionEase =
          std::max(target, animation.selectionEase - step);

    animation.wiggle.update(frame.frameDelta);
    animation.bigBounce.update(frame.frameDelta);
    animation.rotate.update(frame.frameDelta);
  }

  this->mountainCamera.update(frame.frameDelta);

  const RenderView view =
      this->mountainCamera.getView(VIEW_WIDTH / VIEW_HEIGHT);
  this->getRenderSpace().setView3D(view);

  Transform3D skyboxTransform;
  skyboxTransform.setPosition(
      {view.position.x,
       view.position.y + SKYBOX_Y_OFFSET - view.position.y * SKYBOX_Y_SCALE,
       view.position.z});
  this->skyboxInstance.setTransform(skyboxTransform);

  this->fogAngle -= frame.frameDelta * FOG_ROTATE_SPEED;
  Transform3D fogTransform;
  fogTransform.setRotation(
      Quat::fromAxisAngle({0.0f, 1.0f, 0.0f}, this->fogAngle));
  this->fogFarInstance.setTransform(fogTransform);
  this->fogNearInstance.setTransform(fogTransform);
}

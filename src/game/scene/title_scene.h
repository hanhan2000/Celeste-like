#pragma once

#include "engine/animation/wiggler.h"
#include "engine/audio/audio_types.h"
#include "engine/render/mesh_instance.h"
#include "engine/scenes/scene.h"
#include "engine/ui/menu.h"
#include "game/render/mountain_camera.h"

#include <array>
#include <memory>
#include <vector>

class BitmapFont;
class Subtexture;
class TitleCanvasItem;

class TitleScene : public Scene {
private:
  friend class TitleCanvasItem;

  struct MenuAnimation {
    float selectionEase = 0.0f;
    Wiggler wiggle;
    Wiggler bigBounce;
    Wiggler rotate;
    bool confirmed = false;
  };

  Menu menu;

  std::array<const Subtexture *, 4> menuIcons{};
  BitmapFont *menuFont = nullptr;

  // 标题画面与主菜单目前合并在同一个 Scene，BGM 生命周期跟随 TitleScene；
  // 后续拆成多个菜单场景时，再上移到引擎级的音乐服务。
  AudioHandle musicHandle = INVALID_AUDIO_HANDLE;

  MountainCamera mountainCamera;
  MeshInstance mountainInstance;
  MeshInstance mountainWallInstance;
  MeshInstance skyboxInstance;
  MeshInstance buildingsInstance;
  MeshInstance fogFarInstance;
  MeshInstance fogNearInstance;

  float fogAngle = 0.0f;

  std::vector<MenuAnimation> menuAnimations;
  float selectionFlashTime = 0.0f;
  bool selectionFlashAlternate = false;
  bool pendingConfirm = false;
  float confirmDelay = 0.0f;

  std::unique_ptr<TitleCanvasItem> canvasItem;

  void moveSelection(int direction);
  void confirmSelection();
  void playUiSound(const char *path);

public:
  TitleScene();
  ~TitleScene() override;

  ViewportConfig getViewportConfig() const override;

  RenderPipelineType getRenderPipelineType() const override {
    return RenderPipelineType::Forward3D;
  }

  void open() override;

  void update(double dt) override;

  void present(const RenderFrame &frame) override;
};

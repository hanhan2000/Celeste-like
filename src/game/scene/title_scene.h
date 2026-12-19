#pragma once

#include "engine/audio/audio_types.h"
#include "engine/render/lighting.h"
#include "engine/render/mesh_instance.h"
#include "engine/scenes/scene.h"
#include "engine/ui/menu.h"
#include "game/render/mountain_camera.h"

#include <memory>

class BitmapFont;
class Subtexture;
class TitleCanvasItem;

class TitleScene : public Scene {
private:
  friend class TitleCanvasItem;

  Menu menu;

  const Subtexture *logo = nullptr;
  BitmapFont *menuFont = nullptr;

  // 标题画面与主菜单目前合并在同一个 Scene，BGM 生命周期跟随 TitleScene；
  // 后续拆成多个菜单场景时，再上移到引擎级的音乐服务。
  AudioHandle musicHandle = INVALID_AUDIO_HANDLE;

  MountainCamera mountainCamera;
  DirectionalLight mountainLight;
  MeshInstance mountainInstance;

  std::unique_ptr<TitleCanvasItem> canvasItem;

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

#pragma once

#include "engine/math/mat4.h"
#include "engine/math/vec.h"
#include "engine/render/canvas_display_list.h"
#include "engine/render/camera_effect.h"
#include "engine/render/fullscreen_effect.h"
#include "engine/render/lighting.h"
#include "engine/render/light2d.h"
#include "engine/render/post_process.h"
#include "engine/render/render_extension.h"
#include "engine/render/render_resource_id.h"
#include "engine/render/render_view.h"
#include "engine/render/viewport.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace celeste::render {

class RenderWorld;

enum class ViewRenderMode {
  LOGICAL,
  PRESENTATION,
  FIXED_SCALE,
};

enum class ViewLayerSource {
  Scene3D,
  Canvas,
};

// 一个 RenderGroup 的内容合成计划中的顺序项。
struct ViewLayer {
  ViewLayerSource source = ViewLayerSource::Canvas;
  int renderLayer = -1;
  PostProcessConfig postProcess;
  std::shared_ptr<const RenderExtensionData> data;
};

// 一个渲染组的呈现策略：目标分辨率、像素对齐、采样和清屏。
struct RenderGroupPresentation {
  ViewRenderMode renderMode = ViewRenderMode::LOGICAL;
  float renderScale = 1.0f;
  bool pixelSnap = true;
  ViewportConfig::Filter filter = ViewportConfig::Filter::NEAREST;
  bool subpixelPresent = false;
  // 直通 RGBA。不透明基础层 alpha=1；透明覆盖层 alpha=0。
  math::Vec4 background{0.004f, 0.005f, 0.008f, 1.0f};
};

// 一个独立的渲染目标及其内容层。组内内容共享目标与呈现策略。
struct RenderGroup {
  RenderGroupPresentation presentation;
  ViewRendererId renderer;
  std::vector<ViewLayer> layers;
  std::vector<FullscreenEffectInstance> effects;
  std::shared_ptr<const RenderExtensionData> data;
};

// 场景端持久视图配置，只在 Game Thread 上读写。
// View 共享相机状态；groups 是有序的最终呈现层。
struct WorldView {
  RenderWorld *world = nullptr;
  ViewportConfig viewport;
  View2D view2D;
  View3D view3D;
  ViewZoom zoom;
  CameraEffectStack cameraEffects;
  std::shared_ptr<const RenderExtensionData> data;
  std::vector<RenderGroup> groups;

  WorldView() = default;
  WorldView(const WorldView &) = delete;
  WorldView &operator=(const WorldView &) = delete;
  WorldView(WorldView &&) noexcept = default;
  WorldView &operator=(WorldView &&) noexcept = default;
};

struct MeshDrawPacket {
  MeshResourceId mesh;
  MaterialResourceId material;
  math::Mat4 model;
  bool castShadow = true;
};

struct WorldPacket {
  std::vector<MeshDrawPacket> meshes;
  RenderLighting lighting;
};

struct ViewLayerPacket {
  bool scene3D = false;
  CanvasDisplayList canvas;
  RenderLighting2D lighting2D;
  PostProcessConfig postProcess;
  std::shared_ptr<const RenderExtensionData> data;
};

struct RenderGroupPacket {
  RenderGroupPresentation presentation;
  ViewRendererId renderer;
  std::vector<ViewLayerPacket> layers;
  std::vector<FullscreenEffectInstance> effects;
  std::shared_ptr<const RenderExtensionData> data;
};

struct ViewPacket {
  int worldIndex = -1;

  ViewportConfig viewport;
  View2D view2D;
  View3D view3D;
  ViewZoom zoom;
  std::shared_ptr<const RenderExtensionData> data;
  std::vector<RenderGroupPacket> groups;
};

struct CanvasLayerPacket {
  int layoutView = -1;
  View2D view{{0.0f, 0.0f}, {1920.0f, 1080.0f}};
  ViewportConfig viewport;
  bool visible = true;
  CanvasDisplayList displayList;
};

struct RenderFramePacket {
  std::uint64_t frameNumber = 0;

  std::vector<WorldPacket> worlds;
  std::vector<ViewPacket> views;
  std::vector<CanvasLayerPacket> layers;

  math::Vec3 clearColor{0.08f, 0.09f, 0.12f};
};

} // namespace celeste::render

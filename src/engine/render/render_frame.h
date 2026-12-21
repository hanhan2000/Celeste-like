#pragma once

#include "engine/math/mat4.h"
#include "engine/math/vec.h"
#include "engine/render/canvas_display_list.h"
#include "engine/render/camera_effect.h"
#include "engine/render/lighting.h"
#include "engine/render/post_process.h"
#include "engine/render/render_resource_id.h"
#include "engine/render/render_view.h"
#include "engine/render/viewport.h"

#include <cstdint>
#include <vector>

namespace celeste::render {

class RenderWorld;

struct RenderSettings {
  bool render3D = true;
};

enum class ViewRenderMode {
  LOGICAL,
  PRESENTATION,
  FIXED_SCALE,
};

enum class ViewLayerSource {
  Scene3D,
  Canvas,
};

// 一个 View 的合成计划中的顺序项。
struct ViewLayer {
  ViewLayerSource source = ViewLayerSource::Canvas;
  int renderLayer = -1;
  PostProcessConfig postProcess;
};

// 场景端持久视图配置，只在 Game Thread 上读写。
struct WorldView {
  RenderWorld *world = nullptr;
  ViewportConfig viewport;
  ViewRenderMode renderMode = ViewRenderMode::LOGICAL;
  float renderScale = 1.0f;
  View2D view2D;
  View3D view3D;
  ViewZoom zoom;
  RenderSettings settings;
  CameraEffectStack cameraEffects;
  std::vector<ViewLayer> layers;
  math::Vec3 background{0.004f, 0.005f, 0.008f};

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
  PostProcessConfig postProcess;
};

struct ViewPacket {
  int worldIndex = -1;

  ViewportConfig viewport;
  ViewRenderMode renderMode = ViewRenderMode::LOGICAL;
  float renderScale = 1.0f;
  View2D view2D;
  View3D view3D;
  ViewZoom zoom;

  math::Vec3 background{0.004f, 0.005f, 0.008f};

  std::vector<ViewLayerPacket> layers;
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

#pragma once

#include "engine/math/mat4.h"
#include "engine/math/vec.h"
#include "engine/render/canvas_display_list.h"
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
  PostProcessConfig postProcess;
};

// 场景端持久视图配置，只在 Game Thread 上读写。
struct WorldView {
  RenderWorld *world = nullptr;
  ViewportConfig viewport;
  View2D view2D;
  View3D view3D;
  ViewZoom zoom;
  RenderSettings settings;
  math::Vec3 background{0.004f, 0.005f, 0.008f};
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

struct ViewPacket {
  int worldIndex = -1;

  ViewportConfig viewport;
  View2D view2D;
  View3D view3D;
  ViewZoom zoom;

  bool render3D = true;
  PostProcessConfig postProcess;
  math::Vec3 background{0.004f, 0.005f, 0.008f};

  CanvasDisplayList worldCanvas;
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

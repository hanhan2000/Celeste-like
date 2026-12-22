#pragma once

#include "engine/render/render_graph.h"

namespace celeste::render {

struct RenderResources {
  // 当前 Layer 的原始场景目标；3D 时包含深度附件。
  // 深度在 pass 内通过 RenderPassContext::getTarget(scene).depthTexture 读取。
  RenderGraph::TextureHandle scene;
  // 3D 阴影图。
  RenderGraph::TextureHandle shadow;
  // 3D 泛光结果。
  RenderGraph::TextureHandle glow;
  // 2D 光照解析前的 HDR 光照结果。
  RenderGraph::TextureHandle lighting;
  // 当前 Layer 经过内置处理后的颜色。
  RenderGraph::TextureHandle layerColor;
  // 当前 View 合成后的颜色。
  RenderGraph::TextureHandle viewColor;
  bool sceneHasDepth = false;
};

}

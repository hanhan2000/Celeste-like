#pragma once

#include "engine/render/render_resource_id.h"

#include <memory>

namespace celeste::render {

struct RenderPipelineTag {};
struct ViewRendererTag {};

// 0 表示内置默认实现。
using RenderPipelineId = RenderResourceId<RenderPipelineTag>;
using ViewRendererId = RenderResourceId<ViewRendererTag>;

// 游戏线程提交、渲染线程只读的数据。
struct RenderExtensionData {
  virtual ~RenderExtensionData() = default;
};

}

#pragma once

#include "engine/math/mat3.h"
#include "engine/math/mat4.h"
#include "engine/render/lighting.h"
#include "engine/render/render_view.h"
#include "engine/render/shader.h"
#include "engine/render/shadow_map.h"
#include "engine/rhi/types.h"

#include <string>
#include <vector>

namespace celeste::rhi {
class RenderDevice;
class CommandList;
} // namespace celeste::rhi

namespace celeste::core {
class Transform3D;
}

namespace celeste::render {

class Mesh;
class Material;

class Renderer3D {
private:
  struct DrawItem {
    const Mesh *mesh = nullptr;
    const Material *material = nullptr;
    math::Mat4 model;
    math::Mat3 normal;
    math::Vec3 worldCenter;
    float viewDepth = 0.0f;
    bool castShadow = true;
  };

  struct FrameUniforms {
    math::Mat4 viewProjection;
    math::Mat4 lightSpaceMatrix;
    float cameraPosition[4] = {};
    float ambientColor[4] = {};
    float lightDirections[MAX_DIRECTIONAL_LIGHTS][4] = {};
    float lightColors[MAX_DIRECTIONAL_LIGHTS][4] = {};
    float params[4] = {};
  };

  struct ObjectPushConstants {
    math::Mat4 model;
    math::Mat4 normalMatrix;
  };

  std::vector<DrawItem> items;
  RenderView view;
  RenderLighting lighting;

  Shader shadowShader;
  ShadowMap shadowMap;

  rhi::RenderDevice *device = nullptr;
  rhi::PipelineHandle shadowPipeline;
  rhi::BufferHandle frameUniformBuffer;
  rhi::CommandList *commandList = nullptr;
  rhi::RenderTargetHandle target;
  rhi::ClearDesc clear;

  bool active = false;
  bool shadowEnabled = false;
  math::Mat4 lightSpaceMatrix;

  void renderShadowPass();
  void renderOpaquePass();
  void renderTransparentPass();

  bool computeLightSpace(math::Mat4 &out) const;

public:
  bool create(rhi::RenderDevice &device, const std::string &assetRoot);
  void destroy();

  void begin(rhi::CommandList &commandList, rhi::RenderTargetHandle target,
             const rhi::ClearDesc &clear, const RenderView &view,
             const RenderLighting &lighting);
  void draw(const Mesh &mesh, const Material &material,
            const core::Transform3D &transform, bool castShadow = true);
  void end();
};

} // namespace celeste::render

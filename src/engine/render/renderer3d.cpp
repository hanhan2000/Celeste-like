#include "engine/render/renderer3d.h"

#include "engine/core/transform.h"
#include "engine/render/material.h"
#include "engine/render/mesh.h"
#include "engine/render/mesh_data.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

namespace celeste::render {

using namespace celeste::core;
using namespace celeste::math;

namespace {

Mat4 toNormalMatrix4(const Mat3 &normal) {
  Mat4 result;
  result.m[0] = normal.m[0];
  result.m[1] = normal.m[1];
  result.m[2] = normal.m[2];
  result.m[4] = normal.m[3];
  result.m[5] = normal.m[4];
  result.m[6] = normal.m[5];
  result.m[8] = normal.m[6];
  result.m[9] = normal.m[7];
  result.m[10] = normal.m[8];
  return result;
}

} // namespace

bool Renderer3D::create(rhi::RenderDevice &device,
                        const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout shadowLayout;
  shadowLayout.uniformBuffers = {{"Frame", 1}};
  shadowLayout.pushConstantSize = 128;
  if (!this->shadowShader.load(device,
                               assetRoot + "/shaders/3d/shadow.vert",
                               assetRoot + "/shaders/3d/shadow.frag",
                               shadowLayout)) {
    this->destroy();
    return false;
  }

  rhi::PipelineDesc pipelineDesc;
  pipelineDesc.shader = this->shadowShader.getHandle();
  pipelineDesc.vertexLayout = meshVertexLayout();
  pipelineDesc.topology = rhi::PrimitiveTopology::Triangles;
  pipelineDesc.blend = rhi::BlendMode::None;
  pipelineDesc.cull = rhi::CullMode::Back;
  pipelineDesc.depthTest = true;
  pipelineDesc.depthWrite = true;
  pipelineDesc.hasColor = false;
  pipelineDesc.hasDepth = true;
  pipelineDesc.colorFormat = rhi::TextureFormat::RGBA16F;
  this->shadowPipeline = device.createPipeline(pipelineDesc);

  const rhi::BufferDesc frameDesc{sizeof(FrameUniforms),
                                  rhi::BufferUsage::Uniform, true};
  this->frameUniformBuffer = device.createBuffer(frameDesc, nullptr);

  if (!this->shadowPipeline || !this->frameUniformBuffer ||
      !this->shadowMap.create(device, 2048)) {
    this->destroy();
    return false;
  }

  return true;
}

void Renderer3D::destroy() {
  this->shadowMap.destroy();
  if (this->device != nullptr) {
    if (this->shadowPipeline)
      this->device->destroyPipeline(this->shadowPipeline);
    if (this->frameUniformBuffer)
      this->device->destroyBuffer(this->frameUniformBuffer);
  }
  this->shadowShader.destroy();

  this->device = nullptr;
  this->shadowPipeline = {};
  this->frameUniformBuffer = {};
  this->commandList = nullptr;
  this->active = false;
  this->items.clear();
}

void Renderer3D::begin(rhi::CommandList &commandList,
                       rhi::RenderTargetHandle target,
                       const rhi::ClearDesc &clear, const RenderView &view,
                       const RenderLighting &lighting) {
  this->commandList = &commandList;
  this->target = target;
  this->clear = clear;
  this->view = view;
  this->lighting = lighting;
  this->items.clear();
  this->active = true;
  this->shadowEnabled = false;
}

void Renderer3D::draw(const Mesh &mesh, const Material &material,
                      const Transform3D &transform, bool castShadow) {
  if (!this->active)
    return;

  DrawItem item;
  item.mesh = &mesh;
  item.material = &material;
  item.model = transform.getModelMatrix();
  item.normal = Mat3::normalMatrix(item.model);
  item.worldCenter = item.model.transformPoint(mesh.getBoundsCenter());
  item.viewDepth = -this->view.view.transformPoint(item.worldCenter).z;
  item.castShadow = castShadow;
  this->items.push_back(item);
}

bool Renderer3D::computeLightSpace(Mat4 &out) const {
  if (this->lighting.shadowLightIndex < 0)
    return false;

  Vec3 boundsMin{std::numeric_limits<float>::max(),
                 std::numeric_limits<float>::max(),
                 std::numeric_limits<float>::max()};
  Vec3 boundsMax{std::numeric_limits<float>::lowest(),
                 std::numeric_limits<float>::lowest(),
                 std::numeric_limits<float>::lowest()};
  bool hasBounds = false;

  for (const DrawItem &item : this->items) {
    if (item.mesh == nullptr || item.material == nullptr ||
        !item.castShadow || item.material->getRenderState().blend)
      continue;

    const Vec3 &min = item.mesh->getBoundsMin();
    const Vec3 &max = item.mesh->getBoundsMax();

    for (int x = 0; x < 2; x++) {
      for (int y = 0; y < 2; y++) {
        for (int z = 0; z < 2; z++) {
          const Vec3 corner = item.model.transformPoint(
              {x == 0 ? min.x : max.x, y == 0 ? min.y : max.y,
               z == 0 ? min.z : max.z});
          boundsMin.x = std::min(boundsMin.x, corner.x);
          boundsMin.y = std::min(boundsMin.y, corner.y);
          boundsMin.z = std::min(boundsMin.z, corner.z);
          boundsMax.x = std::max(boundsMax.x, corner.x);
          boundsMax.y = std::max(boundsMax.y, corner.y);
          boundsMax.z = std::max(boundsMax.z, corner.z);
          hasBounds = true;
        }
      }
    }
  }

  if (!hasBounds)
    return false;

  const Vec3 center = (boundsMin + boundsMax) * 0.5f;
  const float radius =
      std::max((boundsMax - boundsMin).length() * 0.5f, 0.5f);

  Vec3 lightDirection =
      this->lighting.directionalLights[this->lighting.shadowLightIndex]
          .direction;
  if (lightDirection.length() <= 0.0001f)
    lightDirection = {0.0f, -1.0f, 0.0f};
  else
    lightDirection = lightDirection.normalized();

  Vec3 up{0.0f, 1.0f, 0.0f};
  if (std::abs(Vec3::dot(lightDirection, up)) > 0.99f)
    up = {0.0f, 0.0f, 1.0f};

  const float distance = radius * 2.0f + 1.0f;
  const Vec3 lightPosition = center - lightDirection * distance;
  const Mat4 lightView = Mat4::lookAt(lightPosition, center, up);
  const Mat4 lightProjection = Mat4::orthographic(
      -radius, radius, -radius, radius, 0.1f, radius * 4.0f + 10.0f);

  out = lightProjection * lightView;
  return true;
}

void Renderer3D::renderShadowPass() {
  rhi::CommandList &commandList = *this->commandList;
  rhi::ClearDesc clear;
  clear.depth = true;
  commandList.beginRenderTarget(this->shadowMap.getTarget(), clear);
  commandList.bindPipeline(this->shadowPipeline);
  commandList.bindUniformBuffer(1, this->frameUniformBuffer);

  ObjectPushConstants push{};
  for (const DrawItem &item : this->items) {
    if (item.mesh == nullptr || item.material == nullptr)
      continue;
    if (!item.castShadow || item.material->getRenderState().blend)
      continue;

    push.model = item.model;
    push.normalMatrix = toNormalMatrix4(item.normal);
    commandList.setPushConstants(&push, sizeof(push));
    item.mesh->draw(commandList);
  }

  commandList.endRenderTarget();
}

void Renderer3D::renderOpaquePass() {
  std::vector<const DrawItem *> opaque;
  for (const DrawItem &item : this->items) {
    if (item.material == nullptr || item.mesh == nullptr)
      continue;
    if (item.material->getRenderState().blend)
      continue;

    opaque.push_back(&item);
  }

  std::stable_sort(opaque.begin(), opaque.end(),
                   [](const DrawItem *a, const DrawItem *b) {
                     if (a->material != b->material)
                       return std::less<const Material *>{}(a->material,
                                                            b->material);
                     return a->viewDepth < b->viewDepth;
                   });

  rhi::CommandList &commandList = *this->commandList;
  const Material *current = nullptr;
  for (const DrawItem *item : opaque) {
    if (item->material != current) {
      current = item->material;
      current->bind(commandList);
      commandList.bindUniformBuffer(1, this->frameUniformBuffer);
    }

    ObjectPushConstants push{};
    push.model = item->model;
    push.normalMatrix = toNormalMatrix4(item->normal);
    commandList.setPushConstants(&push, sizeof(push));
    item->mesh->draw(commandList);
  }
}

void Renderer3D::renderTransparentPass() {
  std::vector<const DrawItem *> transparent;
  for (const DrawItem &item : this->items) {
    if (item.material == nullptr || item.mesh == nullptr)
      continue;
    if (!item.material->getRenderState().blend)
      continue;

    transparent.push_back(&item);
  }

  std::stable_sort(transparent.begin(), transparent.end(),
                   [](const DrawItem *a, const DrawItem *b) {
                     return a->viewDepth > b->viewDepth;
                   });

  rhi::CommandList &commandList = *this->commandList;
  const Material *current = nullptr;
  for (const DrawItem *item : transparent) {
    if (item->material != current) {
      current = item->material;
      current->bind(commandList);
      commandList.bindUniformBuffer(1, this->frameUniformBuffer);
    }

    ObjectPushConstants push{};
    push.model = item->model;
    push.normalMatrix = toNormalMatrix4(item->normal);
    commandList.setPushConstants(&push, sizeof(push));
    item->mesh->draw(commandList);
  }
}

void Renderer3D::end() {
  if (!this->active)
    return;
  this->active = false;

  if (this->commandList == nullptr)
    return;

  rhi::CommandList &commandList = *this->commandList;
  if (this->items.empty()) {
    commandList.beginRenderTarget(this->target, this->clear);
    commandList.endRenderTarget();
    return;
  }

  this->shadowEnabled = this->lighting.shadowLightIndex >= 0 &&
                        this->computeLightSpace(this->lightSpaceMatrix);

  FrameUniforms frame{};
  frame.viewProjection = this->view.projection * this->view.view;
  frame.lightSpaceMatrix = this->lightSpaceMatrix;
  frame.cameraPosition[0] = this->view.position.x;
  frame.cameraPosition[1] = this->view.position.y;
  frame.cameraPosition[2] = this->view.position.z;
  frame.cameraPosition[3] = 1.0f;
  frame.ambientColor[0] = this->lighting.ambient.x;
  frame.ambientColor[1] = this->lighting.ambient.y;
  frame.ambientColor[2] = this->lighting.ambient.z;
  frame.ambientColor[3] = 1.0f;
  for (int i = 0; i < MAX_DIRECTIONAL_LIGHTS; i++) {
    const DirectionalLightData &light = this->lighting.directionalLights[i];
    frame.lightDirections[i][0] = light.direction.x;
    frame.lightDirections[i][1] = light.direction.y;
    frame.lightDirections[i][2] = light.direction.z;
    frame.lightColors[i][0] = light.color.x;
    frame.lightColors[i][1] = light.color.y;
    frame.lightColors[i][2] = light.color.z;
  }
  frame.params[0] = static_cast<float>(this->lighting.directionalLightCount);
  frame.params[1] = this->shadowEnabled ? 1.0f : 0.0f;
  frame.params[2] = static_cast<float>(this->lighting.shadowLightIndex);
  commandList.updateBuffer(this->frameUniformBuffer, 0, &frame, sizeof(frame));

  if (this->shadowEnabled)
    this->renderShadowPass();

  commandList.beginRenderTarget(this->target, this->clear);
  commandList.bindUniformBuffer(1, this->frameUniformBuffer);
  if (this->shadowEnabled) {
    commandList.bindTexture(1, this->shadowMap.getDepthTexture());
    commandList.bindSampler(1, this->shadowMap.getSampler());
  }
  this->renderOpaquePass();
  this->renderTransparentPass();
  commandList.endRenderTarget();
}

} // namespace celeste::render

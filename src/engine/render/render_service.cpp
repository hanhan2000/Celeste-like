#include "engine/render/render_service.h"

#include "engine/render/default_view_renderer.h"
#include "engine/render/render_command.h"
#include "engine/render/render_thread.h"
#include "engine/service/service_host.h"
#include "engine/window/window.h"

#include <utility>

namespace celeste::render {

RenderService::RenderService(std::string assetRoot)
    : assetRoot(std::move(assetRoot)) {}

RenderService::~RenderService() = default;

bool RenderService::initialize(service::ServiceHost &host) {
  window::Window *window = host.require<window::Window>();
  if (window == nullptr)
    return false;

  int width = 0;
  int height = 0;
  window->getFrameBufferSize(width, height);
  this->lastFrameBufferWidth = width;
  this->lastFrameBufferHeight = height;

  // GL context 交给 RenderThread 独占；主线程之后不再执行 GL。
  window->releaseContext();

  this->renderThread = std::make_unique<RenderThread>();
  if (!this->renderThread->start(*window, this->assetRoot, width, height)) {
    this->renderThread.reset();
    window->makeContextCurrent();
    return false;
  }

  return true;
}

void RenderService::shutdown() {
  if (this->renderThread != nullptr) {
    this->renderThread->shutdown();
    this->renderThread.reset();
  }
}

TextureResourceId RenderService::createTexture(
    TextureUpload upload, const rhi::SamplerDesc &sampler) {
  if (this->renderThread == nullptr)
    return {};

  const TextureResourceId id{this->nextTextureId.fetch_add(1)};
  this->renderThread->post(CreateTextureCommand{
      .id = id,
      .upload = std::move(upload),
      .sampler = sampler,
  });
  return id;
}

void RenderService::updateTextureSampler(
    TextureResourceId resource, const rhi::SamplerDesc &sampler) {
  if (this->renderThread == nullptr || !resource)
    return;

  this->renderThread->post(UpdateTextureSamplerCommand{
      .id = resource,
      .sampler = sampler,
  });
}

void RenderService::releaseTexture(TextureResourceId resource) {
  if (this->renderThread == nullptr || !resource)
    return;

  this->renderThread->post(DestroyTextureCommand{resource});
}

MeshResourceId RenderService::createMesh(MeshData data) {
  if (this->renderThread == nullptr)
    return {};

  const MeshResourceId id{this->nextMeshId.fetch_add(1)};
  this->renderThread->post(CreateMeshCommand{
      .id = id,
      .data = std::move(data),
  });
  return id;
}

void RenderService::releaseMesh(MeshResourceId resource) {
  if (this->renderThread == nullptr || !resource)
    return;

  this->renderThread->post(DestroyMeshCommand{resource});
}

MaterialResourceId RenderService::createMaterial(MaterialResourceDesc desc) {
  if (this->renderThread == nullptr)
    return {};

  const MaterialResourceId id{this->nextMaterialId.fetch_add(1)};
  this->renderThread->post(CreateMaterialCommand{
      .id = id,
      .desc = std::move(desc),
  });
  return id;
}

ViewRendererId RenderService::registerViewRenderer(
    std::string name, ViewRendererDesc desc) {
  ViewRendererFactory factory = [desc = std::move(desc)]() {
    return std::make_unique<DefaultViewRenderer>(desc);
  };
  return this->registerViewRenderer(std::move(name), std::move(factory));
}

ViewRendererId RenderService::registerViewRenderer(
    std::string name, ViewRendererFactory factory) {
  if (this->renderThread == nullptr)
    return {};

  const ViewRendererId id{this->nextViewRendererId.fetch_add(1)};
  this->renderThread->post(RegisterViewRendererCommand{
      .id = id,
      .name = std::move(name),
      .factory = std::move(factory),
  });
  return id;
}

RenderPipelineId RenderService::registerRenderPipeline(
    std::string name, RenderPipelineFactory factory) {
  if (this->renderThread == nullptr)
    return {};

  const RenderPipelineId id{this->nextRenderPipelineId.fetch_add(1)};
  this->renderThread->post(RegisterRenderPipelineCommand{
      .id = id,
      .name = std::move(name),
      .factory = std::move(factory),
  });
  return id;
}

void RenderService::setRenderPipeline(RenderPipelineId pipeline) {
  if (this->renderThread == nullptr)
    return;

  this->renderThread->post(SetRenderPipelineCommand{
      .pipeline = pipeline,
  });
}

void RenderService::releaseMaterial(MaterialResourceId resource) {
  if (this->renderThread == nullptr || !resource)
    return;

  this->renderThread->post(DestroyMaterialCommand{resource});
}

void RenderService::submitFrameAndWait(RenderFramePacket packet) {
  if (this->renderThread == nullptr)
    return;

  this->renderThread->submitFrameAndWait(std::move(packet));
}

void RenderService::resizeSwapChain(int width, int height) {
  if (this->renderThread == nullptr || width <= 0 || height <= 0)
    return;

  if (width == this->lastFrameBufferWidth &&
      height == this->lastFrameBufferHeight)
    return;

  this->lastFrameBufferWidth = width;
  this->lastFrameBufferHeight = height;
  this->renderThread->post(ResizeSwapChainCommand{
      .width = width,
      .height = height,
  });
}

} // namespace celeste::render

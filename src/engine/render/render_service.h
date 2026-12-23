#pragma once

#include "engine/render/render_frame.h"
#include "engine/render/render_pipeline.h"
#include "engine/render/render_config.h"
#include "engine/render/render_resource_api.h"
#include "engine/render/view_renderer.h"
#include "engine/service/service.h"

#include <atomic>
#include <memory>
#include <string>

namespace celeste::window {
class Window;
}

namespace celeste::render {

class RenderThread;

class RenderService : public service::Service, public RenderResourceApi {
private:
  std::string assetRoot;
  RenderConfig renderConfig;
  std::unique_ptr<RenderThread> renderThread;

  std::atomic<std::uint32_t> nextTextureId{1};
  std::atomic<std::uint32_t> nextMeshId{1};
  std::atomic<std::uint32_t> nextMaterialId{1};
  std::atomic<std::uint32_t> nextViewRendererId{1};
  std::atomic<std::uint32_t> nextRenderPipelineId{1};

  int lastFrameBufferWidth = 0;
  int lastFrameBufferHeight = 0;

public:
  explicit RenderService(std::string assetRoot,
                         RenderConfig renderConfig = {});
  ~RenderService() override;

  RenderService(const RenderService &) = delete;
  RenderService &operator=(const RenderService &) = delete;

  bool initialize(service::ServiceHost &host) override;
  void shutdown() override;

  TextureResourceId createTexture(
      TextureUpload upload, const rhi::SamplerDesc &sampler) override;
  void updateTextureSampler(TextureResourceId resource,
                            const rhi::SamplerDesc &sampler) override;
  void releaseTexture(TextureResourceId resource) override;

  MeshResourceId createMesh(MeshData data) override;
  void releaseMesh(MeshResourceId resource) override;

  MaterialResourceId createMaterial(MaterialResourceDesc desc) override;
  void releaseMaterial(MaterialResourceId resource) override;

  ViewRendererId registerViewRenderer(std::string name,
                                      ViewRendererDesc desc);
  ViewRendererId registerViewRenderer(std::string name,
                                      ViewRendererFactory factory);
  RenderPipelineId registerRenderPipeline(std::string name,
                                          RenderPipelineFactory factory);
  void setRenderPipeline(RenderPipelineId pipeline);

  // 返回时该帧已经完成呈现。
  void submitFrameAndWait(RenderFramePacket packet);
  void resizeSwapChain(int width, int height);
};

} // namespace celeste::render

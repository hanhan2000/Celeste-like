#include "engine/render/render_service.h"

#include "engine/render/canvas_pass.h"
#include "engine/render/composite_pass.h"
#include "engine/render/forward_pass.h"
#include "engine/render/render_frame.h"
#include "engine/render/render_space.h"
#include "engine/service/service_host.h"
#include "engine/window/window.h"

#include <glad/gl.h>
#include <utility>

RenderService::RenderService(std::string assetRoot)
    : viewport(std::make_unique<SimpleTargetViewport>()),
      assetRoot(std::move(assetRoot)) {}

bool RenderService::initialize(ServiceHost &host) {
  Window *window = host.require<Window>();
  if (window == nullptr)
    return false;

  this->window = window;

  if (!this->renderer2D.create(this->assetRoot + "/shaders/component.vert",
                               this->assetRoot + "/shaders/component.frag"))
    return false;

  if (!this->renderer3D.create(this->assetRoot)) {
    this->renderer2D.destroy();
    return false;
  }

  auto pipeline2D = std::make_unique<RenderPipeline>();
  auto canvas2D = std::make_unique<Canvas2DPass>(this->renderer2D);
  auto composite2D = std::make_unique<CompositePass>();
  if (!composite2D->create(this->assetRoot)) {
    this->renderer3D.destroy();
    this->renderer2D.destroy();
    this->window = nullptr;
    return false;
  }

  pipeline2D->addPass(std::move(canvas2D));
  pipeline2D->addPass(std::move(composite2D));
  this->pipeline2D = std::move(pipeline2D);

  auto pipelineForward = std::make_unique<RenderPipeline>();
  auto forward = std::make_unique<Forward3DPass>(this->renderer3D);
  auto canvasForward = std::make_unique<Canvas2DPass>(this->renderer2D);
  auto compositeForward = std::make_unique<CompositePass>();
  if (!compositeForward->create(this->assetRoot)) {
    this->pipeline2D.reset();
    this->renderer3D.destroy();
    this->renderer2D.destroy();
    this->window = nullptr;
    return false;
  }

  pipelineForward->addPass(std::move(forward));
  pipelineForward->addPass(std::move(canvasForward));
  pipelineForward->addPass(std::move(compositeForward));
  this->pipelineForward = std::move(pipelineForward);

  this->activePipeline = this->pipelineForward.get();
  return true;
}

void RenderService::shutdown() {
  this->activePipeline = nullptr;
  this->pipelineForward.reset();
  this->pipeline2D.reset();
  this->viewport.reset();
  this->target3D.destroy();
  this->target2D.destroy();
  this->renderer3D.destroy();
  this->renderer2D.destroy();
  this->window = nullptr;
}

bool RenderService::setViewportConfig(const ViewportConfig &config) {
  if (this->window == nullptr)
    return false;

  if (!this->viewport->init(config, *this->window))
    return false;

  const RenderTargetConfig target3DConfig{
      config.width,
      config.height,
      RenderTargetFormat::RGBA16F,
      true,
      false,
  };
  if (!this->target3D.create(target3DConfig))
    return false;

  const RenderTargetConfig target2DConfig{
      config.width,
      config.height,
      RenderTargetFormat::RGBA8,
      false,
      false,
  };
  if (!this->target2D.create(target2DConfig))
    return false;

  return true;
}

void RenderService::setPipeline(RenderPipelineType type) {
  if (type == RenderPipelineType::Canvas2D)
    this->activePipeline = this->pipeline2D.get();
  else
    this->activePipeline = this->pipelineForward.get();
}

void RenderService::beginFrame() {
  this->target3D.bind();
  glDepthMask(GL_TRUE);
  glDisable(GL_SCISSOR_TEST);
  glClearColor(0.004f, 0.005f, 0.008f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  this->target2D.bind();
  glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
  glClear(GL_COLOR_BUFFER_BIT);
}

void RenderService::render(RenderSpace &space, const RenderFrame &frame) {
  if (this->activePipeline == nullptr || this->viewport == nullptr)
    return;

  RenderTarget *finalTarget = this->viewport->getTarget();
  if (finalTarget == nullptr)
    return;

  RenderContext context{
      space,
      frame,
      &this->target3D,
      &this->target2D,
      finalTarget,
      finalTarget->getWidth(),
      finalTarget->getHeight(),
      this->viewport->getRenderScale(),
      this->viewport->getConfig().pixelSnap,
  };

  this->activePipeline->execute(context);
}

void RenderService::endFrame(float sceneFadeAlpha) {
  if (this->window == nullptr || this->viewport == nullptr)
    return;

  RenderTarget *finalTarget = this->viewport->getTarget();
  if (finalTarget == nullptr)
    return;

  int frameBufferWidth = 0;
  int frameBufferHeight = 0;
  this->window->getFrameBufferSize(frameBufferWidth, frameBufferHeight);

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glViewport(0, 0, frameBufferWidth, frameBufferHeight);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  float x = 0.0f, y = 0.0f, width = 0.0f, height = 0.0f;
  this->viewport->getScreenRect(frameBufferWidth, frameBufferHeight, x, y,
                                width, height);

  this->renderer2D.begin(frameBufferWidth, frameBufferHeight);
  this->renderer2D.drawFrame(*finalTarget, x, y, width, height);
  if (sceneFadeAlpha > 0.0f) {
    this->renderer2D.drawRect(0.0f, 0.0f,
                              static_cast<float>(frameBufferWidth),
                              static_cast<float>(frameBufferHeight),
                              Color::fromHex(0x000000, sceneFadeAlpha));
  }
  this->renderer2D.flush();
}

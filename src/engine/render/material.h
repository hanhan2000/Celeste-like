#pragma once

#include "engine/asset/asset.h"
#include "engine/asset/texture.h"
#include "engine/render/color.h"
#include "engine/render/render_state.h"
#include "engine/render/shader.h"
#include "engine/rhi/types.h"

#include <memory>

namespace celeste::rhi {
class RenderDevice;
class CommandList;
} // namespace celeste::rhi

namespace celeste::render {

struct MaterialDesc;

class Material : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "material";

private:
  rhi::RenderDevice *device = nullptr;
  Shader shader;
  RenderState state;
  Color baseColor{Color::WHITE};
  std::shared_ptr<asset::Texture> baseColorTexture;
  bool flipTextureV = false;
  bool textureSRGB = false;
  bool linearFilter = false;
  bool repeatTexture = false;

  rhi::PipelineHandle pipeline;
  rhi::SamplerHandle sampler;
  rhi::BufferHandle materialUniforms;

public:
  Material() = default;
  ~Material() override;

  Material(const Material &) = delete;
  Material &operator=(const Material &) = delete;

  bool create(asset::AssetManager &assetManager, const MaterialDesc &desc);

  void bind(rhi::CommandList &commandList) const;

  const RenderState &getRenderState() const { return this->state; }
  const Color &getBaseColor() const { return this->baseColor; }
};

} // namespace celeste::render

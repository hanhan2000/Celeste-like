#pragma once

#include "engine/render/render_frame.h"
#include "engine/render/render_resource_types.h"
#include "engine/render/mesh_data.h"
#include "engine/rhi/types.h"

#include <variant>

namespace celeste::render {

struct CreateTextureCommand {
  TextureResourceId id;
  TextureUpload upload;
  rhi::SamplerDesc sampler;
};

struct UpdateTextureSamplerCommand {
  TextureResourceId id;
  rhi::SamplerDesc sampler;
};

struct DestroyTextureCommand {
  TextureResourceId id;
};

struct CreateMeshCommand {
  MeshResourceId id;
  MeshData data;
};

struct DestroyMeshCommand {
  MeshResourceId id;
};

struct CreateMaterialCommand {
  MaterialResourceId id;
  MaterialResourceDesc desc;
};

struct DestroyMaterialCommand {
  MaterialResourceId id;
};

struct RenderFrameCommand {
  RenderFramePacket packet;
};

struct ResizeSwapChainCommand {
  int width = 0;
  int height = 0;
};

using RenderCommand = std::variant<
    CreateTextureCommand,
    UpdateTextureSamplerCommand,
    DestroyTextureCommand,
    CreateMeshCommand,
    DestroyMeshCommand,
    CreateMaterialCommand,
    DestroyMaterialCommand,
    RenderFrameCommand,
    ResizeSwapChainCommand>;

} // namespace celeste::render

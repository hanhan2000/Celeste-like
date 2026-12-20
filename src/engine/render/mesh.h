#pragma once

#include "engine/asset/asset.h"
#include "engine/render/mesh_data.h"
#include "engine/rhi/types.h"

#include <cstdint>

namespace celeste::rhi {
class RenderDevice;
class CommandList;
} // namespace celeste::rhi

namespace celeste::render {

class Mesh : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "mesh";

private:
  rhi::RenderDevice *device = nullptr;
  rhi::BufferHandle vertexBuffer;
  rhi::BufferHandle indexBuffer;
  uint32_t indexCount = 0;

  math::Vec3 boundsMin;
  math::Vec3 boundsMax;

public:
  Mesh() = default;
  ~Mesh() override;

  Mesh(const Mesh &) = delete;
  Mesh &operator=(const Mesh &) = delete;

  bool create(rhi::RenderDevice &device, const MeshData &data);
  void destroy();

  void draw(rhi::CommandList &commandList) const;

  uint32_t getIndexCount() const { return this->indexCount; }

  const math::Vec3 &getBoundsMin() const { return this->boundsMin; }

  const math::Vec3 &getBoundsMax() const { return this->boundsMax; }

  math::Vec3 getBoundsCenter() const {
    return (this->boundsMin + this->boundsMax) * 0.5f;
  }
};

} // namespace celeste::render

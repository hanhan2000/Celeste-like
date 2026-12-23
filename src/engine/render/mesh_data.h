#pragma once

#include "engine/math/vec.h"
#include "engine/rhi/types.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace celeste::render {

struct Vertex3D {
  math::Vec3 position;
  math::Vec3 normal;
  math::Vec2 uv;
};

struct MeshData {
  std::vector<Vertex3D> vertices;
  std::vector<uint32_t> indices;
  math::Vec3 boundsMin;
  math::Vec3 boundsMax;
};

inline rhi::VertexLayout meshVertexLayout() {
  return rhi::VertexLayout{
      .bindings = {{0, sizeof(Vertex3D), rhi::VertexInputRate::PerVertex}},
      .attributes =
          {
              {0, 0, rhi::VertexFormat::Float3,
               static_cast<uint32_t>(offsetof(Vertex3D, position))},
              {1, 0, rhi::VertexFormat::Float3,
               static_cast<uint32_t>(offsetof(Vertex3D, normal))},
              {2, 0, rhi::VertexFormat::Float2,
               static_cast<uint32_t>(offsetof(Vertex3D, uv))},
          },
  };
}

} // namespace celeste::render

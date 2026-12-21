#pragma once

#include <cstdint>

namespace celeste::render {

template <typename Tag>
struct RenderResourceId {
  std::uint32_t id = 0;

  explicit operator bool() const { return this->id != 0; }
  bool operator==(const RenderResourceId &) const = default;
};

struct TextureResourceTag {};
struct MeshResourceTag {};
struct MaterialResourceTag {};

using TextureResourceId = RenderResourceId<TextureResourceTag>;
using MeshResourceId = RenderResourceId<MeshResourceTag>;
using MaterialResourceId = RenderResourceId<MaterialResourceTag>;

} // namespace celeste::render

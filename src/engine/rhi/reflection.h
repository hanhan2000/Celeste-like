#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace celeste::rhi {

enum class ShaderUniformType {
  Unknown,
  Float,
  Int,
  Vec2,
  Vec3,
  Vec4,
  Mat3,
  Mat4,
};

struct ShaderUniformMember {
  std::string name;
  ShaderUniformType type = ShaderUniformType::Unknown;
  std::uint32_t offset = 0;
  std::uint32_t arrayCount = 1;
  std::uint32_t arrayStride = 0;
  std::uint32_t matrixStride = 0;
};

struct ShaderUniformBlock {
  std::string name;
  std::uint32_t size = 0;
  std::vector<ShaderUniformMember> members;
};

struct ShaderTextureBinding {
  std::string name;
  std::uint32_t slot = 0;
};

struct ShaderReflection {
  std::vector<ShaderUniformBlock> uniformBlocks;
  std::vector<ShaderTextureBinding> textures;
};

} // namespace celeste::rhi

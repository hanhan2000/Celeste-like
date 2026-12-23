#pragma once

#include "engine/math/mat3.h"
#include "engine/math/mat4.h"
#include "engine/math/vec.h"
#include "engine/render/render_resource_id.h"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace celeste::rhi {
struct ShaderUniformBlock;
}

namespace celeste::render {

enum class ParameterType {
  Float,
  Int,
  Vec2,
  Vec3,
  Vec4,
  Mat3,
  Mat4,
  Texture2D,
};

using ParameterValue = std::variant<
    float, std::int32_t, math::Vec2, math::Vec3, math::Vec4, math::Mat3,
    math::Mat4, TextureResourceId>;

bool parameterValueMatchesType(ParameterType type,
                               const ParameterValue &value);

struct ParameterDesc {
  std::string name;
  ParameterType type = ParameterType::Float;
  ParameterValue defaultValue = 0.0f;
  std::string defaultTexturePath;
};

struct ParameterMember {
  std::string name;
  ParameterType type = ParameterType::Float;
  std::uint32_t offset = 0;
  std::uint32_t arrayCount = 1;
  std::uint32_t arrayStride = 0;
  std::uint32_t matrixStride = 0;
};

class ParameterLayout {
private:
  std::uint32_t size = 0;
  std::vector<ParameterMember> members;

public:
  ParameterLayout() = default;
  ParameterLayout(std::uint32_t size, std::vector<ParameterMember> members);

  std::uint32_t getSize() const { return this->size; }
  const std::vector<ParameterMember> &getMembers() const {
    return this->members;
  }

  const ParameterMember *find(std::string_view name) const;
};

class ParameterSet {
private:
  std::shared_ptr<const ParameterLayout> layout;
  std::vector<std::uint8_t> bytes;
  std::vector<std::uint8_t> setFlags;

public:
  ParameterSet() = default;
  explicit ParameterSet(std::shared_ptr<const ParameterLayout> layout);

  bool set(std::string_view name, const ParameterValue &value);
  bool isComplete() const;

  const ParameterLayout *getLayout() const { return this->layout.get(); }
  const std::uint8_t *getData() const { return this->bytes.data(); }
  std::uint32_t getSize() const {
    return this->layout != nullptr ? this->layout->getSize() : 0;
  }
};

std::shared_ptr<const ParameterLayout>
createParameterLayout(const rhi::ShaderUniformBlock &block);

} // namespace celeste::render

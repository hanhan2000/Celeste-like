#include "engine/render/parameter.h"

#include "engine/rhi/reflection.h"

#include <cstdio>
#include <cstring>
#include <optional>
#include <utility>

namespace celeste::render {

namespace {

std::optional<ParameterType> toParameterType(rhi::ShaderUniformType type) {
  switch (type) {
  case rhi::ShaderUniformType::Float:
    return ParameterType::Float;
  case rhi::ShaderUniformType::Int:
    return ParameterType::Int;
  case rhi::ShaderUniformType::Vec2:
    return ParameterType::Vec2;
  case rhi::ShaderUniformType::Vec3:
    return ParameterType::Vec3;
  case rhi::ShaderUniformType::Vec4:
    return ParameterType::Vec4;
  case rhi::ShaderUniformType::Mat3:
    return ParameterType::Mat3;
  case rhi::ShaderUniformType::Mat4:
    return ParameterType::Mat4;
  case rhi::ShaderUniformType::Unknown:
    return std::nullopt;
  }
  return std::nullopt;
}

bool writeParameter(std::vector<std::uint8_t> &bytes,
                    const ParameterMember &member,
                    const ParameterValue &value) {
  const auto write = [&bytes, &member](const void *source, std::size_t size,
                                       std::uint32_t offset) {
    if (static_cast<std::size_t>(offset) + size > bytes.size())
      return false;
    std::memcpy(bytes.data() + offset, source, size);
    return true;
  };

  switch (member.type) {
  case ParameterType::Float: {
    const auto *v = std::get_if<float>(&value);
    return v != nullptr && write(v, sizeof(float), member.offset);
  }
  case ParameterType::Int: {
    const auto *v = std::get_if<std::int32_t>(&value);
    return v != nullptr && write(v, sizeof(std::int32_t), member.offset);
  }
  case ParameterType::Vec2: {
    const auto *v = std::get_if<math::Vec2>(&value);
    if (v == nullptr)
      return false;
    const float data[2] = {v->getX(), v->getY()};
    return write(data, sizeof(data), member.offset);
  }
  case ParameterType::Vec3: {
    const auto *v = std::get_if<math::Vec3>(&value);
    if (v == nullptr)
      return false;
    const float data[3] = {v->x, v->y, v->z};
    return write(data, sizeof(data), member.offset);
  }
  case ParameterType::Vec4: {
    const auto *v = std::get_if<math::Vec4>(&value);
    if (v == nullptr)
      return false;
    const float data[4] = {v->x, v->y, v->z, v->w};
    return write(data, sizeof(data), member.offset);
  }
  case ParameterType::Mat3: {
    const auto *v = std::get_if<math::Mat3>(&value);
    if (v == nullptr)
      return false;
    const std::uint32_t stride =
        member.matrixStride > 0 ? member.matrixStride : 16;
    for (std::uint32_t column = 0; column < 3; ++column) {
      if (!write(v->m + column * 3, sizeof(float) * 3,
                 member.offset + column * stride))
        return false;
    }
    return true;
  }
  case ParameterType::Mat4: {
    const auto *v = std::get_if<math::Mat4>(&value);
    if (v == nullptr)
      return false;
    const std::uint32_t stride =
        member.matrixStride > 0 ? member.matrixStride : 16;
    for (std::uint32_t column = 0; column < 4; ++column) {
      if (!write(v->m + column * 4, sizeof(float) * 4,
                 member.offset + column * stride))
        return false;
    }
    return true;
  }
  case ParameterType::Texture2D:
    return false;
  }
  return false;
}

} // namespace

bool parameterValueMatchesType(ParameterType type,
                               const ParameterValue &value) {
  switch (type) {
  case ParameterType::Float:
    return std::holds_alternative<float>(value);
  case ParameterType::Int:
    return std::holds_alternative<std::int32_t>(value);
  case ParameterType::Vec2:
    return std::holds_alternative<math::Vec2>(value);
  case ParameterType::Vec3:
    return std::holds_alternative<math::Vec3>(value);
  case ParameterType::Vec4:
    return std::holds_alternative<math::Vec4>(value);
  case ParameterType::Mat3:
    return std::holds_alternative<math::Mat3>(value);
  case ParameterType::Mat4:
    return std::holds_alternative<math::Mat4>(value);
  case ParameterType::Texture2D:
    return std::holds_alternative<TextureResourceId>(value);
  }
  return false;
}

ParameterLayout::ParameterLayout(std::uint32_t size,
                                 std::vector<ParameterMember> members)
    : size(size), members(std::move(members)) {}

const ParameterMember *ParameterLayout::find(std::string_view name) const {
  for (const ParameterMember &member : this->members) {
    if (member.name == name)
      return &member;
  }
  return nullptr;
}

ParameterSet::ParameterSet(std::shared_ptr<const ParameterLayout> layout)
    : layout(std::move(layout)) {
  if (this->layout == nullptr)
    return;

  this->bytes.assign(this->layout->getSize(), 0);
  this->setFlags.assign(this->layout->getMembers().size(), 0);
}

bool ParameterSet::set(std::string_view name, const ParameterValue &value) {
  if (this->layout == nullptr)
    return false;

  const auto &members = this->layout->getMembers();
  for (std::size_t i = 0; i < members.size(); ++i) {
    const ParameterMember &member = members[i];
    if (member.name != name)
      continue;

    if (member.arrayCount != 1)
      return false;
    if (!parameterValueMatchesType(member.type, value))
      return false;
    if (!writeParameter(this->bytes, member, value))
      return false;

    this->setFlags[i] = 1;
    return true;
  }
  return false;
}

bool ParameterSet::isComplete() const {
  for (std::uint8_t flag : this->setFlags) {
    if (flag == 0)
      return false;
  }
  return true;
}

std::shared_ptr<const ParameterLayout>
createParameterLayout(const rhi::ShaderUniformBlock &block) {
  std::vector<ParameterMember> members;
  members.reserve(block.members.size());

  for (const rhi::ShaderUniformMember &source : block.members) {
    const auto type = toParameterType(source.type);
    if (!type.has_value()) {
      std::fprintf(stderr, "参数块 %s 含不支持的参数类型: %s\n",
                   block.name.c_str(), source.name.c_str());
      return nullptr;
    }

    members.push_back(ParameterMember{source.name, *type, source.offset,
                                      source.arrayCount, source.arrayStride,
                                      source.matrixStride});
  }

  return std::make_shared<ParameterLayout>(block.size, std::move(members));
}

} // namespace celeste::render

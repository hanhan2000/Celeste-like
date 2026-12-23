#pragma once

#include "engine/rhi/types.h"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace celeste::render {

struct ShaderSetLayout {
  std::vector<rhi::DescriptorBindingDesc> bindings;
};

struct ShaderLayout {
  std::vector<ShaderSetLayout> sets;
  std::optional<rhi::PushConstantRangeDesc> pushConstants;
};

inline rhi::DescriptorBindingDesc
descriptorBinding(std::string name, std::uint32_t binding,
                  rhi::DescriptorType type, rhi::ShaderStageMask stages,
                  bool dynamicOffset = false) {
  return rhi::DescriptorBindingDesc{
      std::move(name), binding, type, stages, dynamicOffset};
}

} // namespace celeste::render

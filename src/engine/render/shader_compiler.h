#pragma once

#include "engine/render/shader_layout.h"
#include "engine/rhi/types.h"

#include <memory>
#include <string>
#include <vector>

namespace celeste::render {

struct ShaderSource {
  std::string vertex;
  std::string fragment;
};

class ShaderCompiler {
public:
  virtual ~ShaderCompiler() = default;

  virtual bool compile(rhi::Backend backend, const ShaderSource &source,
                       const ShaderLayout *layout,
                       std::vector<rhi::ShaderStageDesc> &stages) const = 0;
};

std::unique_ptr<ShaderCompiler> createShaderCompiler();

} // namespace celeste::render

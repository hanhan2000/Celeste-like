#include "engine/render/shader_compiler.h"

#include <cstdio>

namespace celeste::render {

namespace {

class ShaderCompilerImpl final : public ShaderCompiler {
public:
  bool compile(rhi::Backend backend, const ShaderSource &source,
               const ShaderLayout *, std::vector<rhi::ShaderStageDesc> &stages)
      const override {
    if (backend != rhi::Backend::OpenGL) {
      std::fprintf(stderr, "ShaderCompiler: 当前只实现了 OpenGL 后端\n");
      return false;
    }
    if (source.vertex.empty() || source.fragment.empty()) {
      std::fprintf(stderr, "ShaderCompiler: shader 源为空\n");
      return false;
    }

    stages.clear();
    stages.push_back(rhi::ShaderStageDesc{
        .stage = rhi::ShaderStage::Vertex,
        .format = rhi::ShaderFormat::GLSL,
        .bytecode = std::vector<std::uint8_t>(source.vertex.begin(),
                                              source.vertex.end()),
        .entryPoint = "main",
    });
    stages.push_back(rhi::ShaderStageDesc{
        .stage = rhi::ShaderStage::Fragment,
        .format = rhi::ShaderFormat::GLSL,
        .bytecode = std::vector<std::uint8_t>(source.fragment.begin(),
                                              source.fragment.end()),
        .entryPoint = "main",
    });
    return true;
  }
};

} // namespace

std::unique_ptr<ShaderCompiler> createShaderCompiler() {
  return std::make_unique<ShaderCompilerImpl>();
}

} // namespace celeste::render

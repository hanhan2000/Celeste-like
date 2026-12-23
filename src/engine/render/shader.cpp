#include "engine/render/shader.h"

#include "engine/render/shader_compiler.h"
#include "engine/rhi/device.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <utility>

namespace celeste::render {

namespace {

constexpr const char *FULLSCREEN_VERTEX_SOURCE = R"GLSL(#version 330 core

layout(location = 0) in vec2 aPosition;

out vec2 vUV;

void main() {
  vUV = aPosition * 0.5 + 0.5;
  gl_Position = vec4(aPosition, 0.0, 1.0);
}
)GLSL";

}

bool Shader::readFile(const std::string &path, std::string &out) {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开 shader 文件: %s\n", path.c_str());
    return false;
  }

  std::ostringstream buffer;
  buffer << file.rdbuf();
  out = buffer.str();
  return true;
}

bool Shader::buildAutoLayout(const rhi::ShaderReflection &reflection,
                             const rhi::RenderDeviceCaps &caps,
                             ShaderLayout &out) {
  out = ShaderLayout{};
  std::vector<rhi::DescriptorBindingDesc> set0;
  std::uint32_t nextBinding = 0;

  for (const rhi::ShaderUniformBlock &block : reflection.uniformBlocks) {
    if (block.name == "PushConstants") {
      if (block.size > caps.maxPushConstantSize) {
        std::fprintf(stderr, "Shader: push constant 超过设备上限\n");
        return false;
      }
      out.pushConstants = rhi::PushConstantRangeDesc{
          .blockName = block.name,
          .stages = rhi::ShaderStageMask::AllGraphics,
          .offset = 0,
          .size = block.size,
      };
      continue;
    }

    set0.push_back(rhi::DescriptorBindingDesc{
        .name = block.name,
        .binding = nextBinding++,
        .type = rhi::DescriptorType::UniformBuffer,
        .stages = rhi::ShaderStageMask::AllGraphics,
        .dynamicOffset = false,
    });
  }

  for (const rhi::ShaderTextureBinding &texture : reflection.textures) {
    set0.push_back(rhi::DescriptorBindingDesc{
        .name = texture.name,
        .binding = nextBinding++,
        .type = rhi::DescriptorType::SampledTexture,
        .stages = rhi::ShaderStageMask::AllGraphics,
        .dynamicOffset = false,
    });
  }

  if (!set0.empty())
    out.sets.push_back(ShaderSetLayout{std::move(set0)});
  return true;
}

bool Shader::createFromSources(rhi::RenderDevice &device,
                               const std::string &vertexSource,
                               const std::string &fragmentSource,
                               const ShaderLayout *layout) {
  this->destroy();
  this->device = &device;

  auto compiler = createShaderCompiler();
  if (compiler == nullptr) {
    this->destroy();
    return false;
  }

  ShaderSource source{vertexSource, fragmentSource};
  std::vector<rhi::ShaderStageDesc> stages;
  if (!compiler->compile(device.getBackend(), source, layout, stages)) {
    this->destroy();
    return false;
  }

  this->handle =
      device.createShader(rhi::ShaderDesc{.stages = std::move(stages)});
  if (!this->handle) {
    this->destroy();
    return false;
  }

  this->reflection = device.getShaderReflection(this->handle);
  if (this->reflection == nullptr) {
    this->destroy();
    return false;
  }

  ShaderLayout effectiveLayout;
  if (layout != nullptr) {
    effectiveLayout = *layout;
  } else if (!Shader::buildAutoLayout(*this->reflection, device.getCaps(),
                                      effectiveLayout)) {
    this->destroy();
    return false;
  }

  rhi::PipelineLayoutDesc layoutDesc;
  for (const ShaderSetLayout &setLayout : effectiveLayout.sets) {
    rhi::DescriptorSetLayoutDesc desc;
    desc.bindings = setLayout.bindings;
    const rhi::DescriptorSetLayoutHandle setHandle =
        device.createDescriptorSetLayout(desc);
    if (!setHandle) {
      this->destroy();
      return false;
    }
    this->setLayouts.push_back(setHandle);
    layoutDesc.setLayouts.push_back(setHandle);
  }
  layoutDesc.pushConstants = effectiveLayout.pushConstants;

  for (std::uint32_t set = 0; set < effectiveLayout.sets.size(); ++set) {
    for (const rhi::DescriptorBindingDesc &binding :
         effectiveLayout.sets[set].bindings) {
      if (!this->bindings
               .emplace(binding.name,
                        std::make_pair(set, binding.binding))
               .second) {
        std::fprintf(stderr, "Shader: 资源名重复: %s\n",
                     binding.name.c_str());
        this->destroy();
        return false;
      }
    }
  }

  this->pipelineLayout = device.createPipelineLayout(layoutDesc);
  if (!this->pipelineLayout) {
    this->destroy();
    return false;
  }

  return true;
}

bool Shader::load(rhi::RenderDevice &device, const std::string &vertexPath,
                  const std::string &fragmentPath, const ShaderLayout &layout) {
  std::string vertexSource;
  if (!Shader::readFile(vertexPath, vertexSource))
    return false;

  std::string fragmentSource;
  if (!Shader::readFile(fragmentPath, fragmentSource))
    return false;

  return this->createFromSources(device, vertexSource, fragmentSource, &layout);
}

bool Shader::loadFullscreen(rhi::RenderDevice &device,
                            const std::string &fragmentPath,
                            const ShaderLayout &layout) {
  std::string fragmentSource;
  if (!Shader::readFile(fragmentPath, fragmentSource))
    return false;

  return this->createFromSources(device, FULLSCREEN_VERTEX_SOURCE,
                                 fragmentSource, &layout);
}

bool Shader::loadAuto(rhi::RenderDevice &device,
                      const std::string &vertexPath,
                      const std::string &fragmentPath) {
  std::string vertexSource;
  if (!Shader::readFile(vertexPath, vertexSource))
    return false;

  std::string fragmentSource;
  if (!Shader::readFile(fragmentPath, fragmentSource))
    return false;

  return this->createFromSources(device, vertexSource, fragmentSource,
                                 nullptr);
}

bool Shader::loadFullscreenAuto(rhi::RenderDevice &device,
                                const std::string &fragmentPath) {
  std::string fragmentSource;
  if (!Shader::readFile(fragmentPath, fragmentSource))
    return false;

  return this->createFromSources(device, FULLSCREEN_VERTEX_SOURCE,
                                 fragmentSource, nullptr);
}

void Shader::destroy() {
  if (this->device != nullptr) {
    if (this->pipelineLayout)
      this->device->destroyPipelineLayout(this->pipelineLayout);
    for (rhi::DescriptorSetLayoutHandle setLayout : this->setLayouts) {
      if (setLayout)
        this->device->destroyDescriptorSetLayout(setLayout);
    }
    if (this->handle)
      this->device->destroyShader(this->handle);
  }

  this->device = nullptr;
  this->handle = {};
  this->pipelineLayout = {};
  this->setLayouts.clear();
  this->reflection.reset();
  this->bindings.clear();
}

rhi::DescriptorSetLayoutHandle
Shader::getDescriptorSetLayout(std::uint32_t set) const {
  if (set >= this->setLayouts.size())
    return {};
  return this->setLayouts[set];
}

bool Shader::findBinding(const std::string &name, std::uint32_t &set,
                         std::uint32_t &binding) const {
  const auto found = this->bindings.find(name);
  if (found == this->bindings.end())
    return false;

  set = found->second.first;
  binding = found->second.second;
  return true;
}

bool Shader::hasBinding(const std::string &name) const {
  return this->bindings.find(name) != this->bindings.end();
}

} // namespace celeste::render

#include "shader.h"

#include "engine/rhi/device.h"

#include <cstdio>
#include <fstream>
#include <sstream>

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

bool Shader::load(rhi::RenderDevice &device, const std::string &vertexPath,
                  const std::string &fragmentPath, const ShaderLayout &layout) {
  std::string vertexSource;
  if (!Shader::readFile(vertexPath, vertexSource))
    return false;

  std::string fragmentSource;
  if (!Shader::readFile(fragmentPath, fragmentSource))
    return false;

  return this->createFromSources(device, vertexSource, fragmentSource, layout);
}

bool Shader::loadFullscreen(rhi::RenderDevice &device,
                            const std::string &fragmentPath,
                            const ShaderLayout &layout) {
  std::string fragmentSource;
  if (!Shader::readFile(fragmentPath, fragmentSource))
    return false;

  return this->createFromSources(device, FULLSCREEN_VERTEX_SOURCE,
                                 fragmentSource, layout);
}

bool Shader::createFromSources(rhi::RenderDevice &device,
                               const std::string &vertexSource,
                               const std::string &fragmentSource,
                               const ShaderLayout &layout) {
  this->destroy();

  rhi::ShaderDesc desc;
  desc.stages.push_back({rhi::ShaderStage::Vertex, rhi::ShaderFormat::GLSL,
                         vertexSource});
  desc.stages.push_back({rhi::ShaderStage::Fragment, rhi::ShaderFormat::GLSL,
                         fragmentSource});
  desc.uniformBuffers = layout.uniformBuffers;
  desc.textures = layout.textures;
  desc.pushConstantSize = layout.pushConstantSize;

  this->handle = device.createShader(desc);
  if (!this->handle)
    return false;

  this->device = &device;
  return true;
}

void Shader::destroy() {
  if (this->device != nullptr && this->handle)
    this->device->destroyShader(this->handle);
  this->device = nullptr;
  this->handle = {};
}

const rhi::ShaderReflection *Shader::getReflection() const {
  if (this->device == nullptr || !this->handle)
    return nullptr;
  return this->device->getShaderReflection(this->handle);
}

} // namespace celeste::render

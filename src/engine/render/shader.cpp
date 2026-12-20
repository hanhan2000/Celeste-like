#include "shader.h"

#include "engine/rhi/device.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <utility>

namespace celeste::render {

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
  this->destroy();

  std::string vertexSource;
  if (!Shader::readFile(vertexPath, vertexSource))
    return false;

  std::string fragmentSource;
  if (!Shader::readFile(fragmentPath, fragmentSource))
    return false;

  rhi::ShaderDesc desc;
  desc.stages.push_back({rhi::ShaderStage::Vertex, rhi::ShaderFormat::GLSL,
                         std::move(vertexSource)});
  desc.stages.push_back({rhi::ShaderStage::Fragment, rhi::ShaderFormat::GLSL,
                         std::move(fragmentSource)});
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

} // namespace celeste::render

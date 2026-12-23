#pragma once

#include "engine/rhi/reflection.h"
#include "engine/rhi/types.h"

#include <string>
#include <vector>

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

struct ShaderLayout {
  std::vector<rhi::UniformBufferBindingDesc> uniformBuffers;
  std::vector<rhi::TextureBindingDesc> textures;
  uint32_t pushConstantSize = 0;
};

class Shader {
private:
  rhi::RenderDevice *device = nullptr;
  rhi::ShaderHandle handle;

  static bool readFile(const std::string &path, std::string &out);
  bool createFromSources(rhi::RenderDevice &device,
                         const std::string &vertexSource,
                         const std::string &fragmentSource,
                         const ShaderLayout &layout);

public:
  Shader() = default;
  ~Shader() { this->destroy(); }

  Shader(const Shader &) = delete;
  Shader &operator=(const Shader &) = delete;

  bool load(rhi::RenderDevice &device, const std::string &vertexPath,
            const std::string &fragmentPath, const ShaderLayout &layout);
  // 顶点使用引擎内置的全屏 quad 着色器，fragment 从文件加载。
  bool loadFullscreen(rhi::RenderDevice &device,
                      const std::string &fragmentPath,
                      const ShaderLayout &layout);

  void destroy();

  rhi::ShaderHandle getHandle() const { return this->handle; }
  const rhi::ShaderReflection *getReflection() const;
};

} // namespace celeste::render

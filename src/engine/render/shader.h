#pragma once

#include "engine/render/shader_layout.h"
#include "engine/rhi/reflection.h"
#include "engine/rhi/types.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace celeste::rhi {
class RenderDevice;
struct RenderDeviceCaps;
}

namespace celeste::render {

class Shader {
private:
  rhi::RenderDevice *device = nullptr;
  rhi::ShaderHandle handle;
  rhi::PipelineLayoutHandle pipelineLayout;
  std::vector<rhi::DescriptorSetLayoutHandle> setLayouts;
  std::shared_ptr<const rhi::ShaderReflection> reflection;
  std::unordered_map<std::string, std::pair<std::uint32_t, std::uint32_t>>
      bindings;

  static bool readFile(const std::string &path, std::string &out);
  static bool buildAutoLayout(const rhi::ShaderReflection &reflection,
                              const rhi::RenderDeviceCaps &caps,
                              ShaderLayout &out);
  bool createFromSources(rhi::RenderDevice &device,
                         const std::string &vertexSource,
                         const std::string &fragmentSource,
                         const ShaderLayout *layout);

public:
  Shader() = default;
  ~Shader() { this->destroy(); }

  Shader(const Shader &) = delete;
  Shader &operator=(const Shader &) = delete;

  bool load(rhi::RenderDevice &device, const std::string &vertexPath,
            const std::string &fragmentPath, const ShaderLayout &layout);
  bool loadFullscreen(rhi::RenderDevice &device,
                      const std::string &fragmentPath,
                      const ShaderLayout &layout);
  bool loadAuto(rhi::RenderDevice &device, const std::string &vertexPath,
                const std::string &fragmentPath);
  bool loadFullscreenAuto(rhi::RenderDevice &device,
                          const std::string &fragmentPath);

  void destroy();

  rhi::ShaderHandle getHandle() const { return this->handle; }
  rhi::PipelineLayoutHandle getLayout() const { return this->pipelineLayout; }
  std::shared_ptr<const rhi::ShaderReflection> getReflection() const {
    return this->reflection;
  }
  rhi::DescriptorSetLayoutHandle
  getDescriptorSetLayout(std::uint32_t set) const;
  bool findBinding(const std::string &name, std::uint32_t &set,
                   std::uint32_t &binding) const;
  bool hasBinding(const std::string &name) const;
};

} // namespace celeste::render

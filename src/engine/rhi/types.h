#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace celeste::rhi {

template <typename Tag> struct Handle {
  uint32_t id = 0;

  explicit operator bool() const { return this->id != 0; }
  bool operator==(const Handle &) const = default;
};

struct BufferTag {};

struct TextureTag {};

struct SamplerTag {};

struct ShaderTag {};

struct PipelineTag {};

struct RenderTargetTag {};

struct SwapChainTag {};

struct FenceTag {};

using BufferHandle = Handle<BufferTag>;
using TextureHandle = Handle<TextureTag>;
using SamplerHandle = Handle<SamplerTag>;
using ShaderHandle = Handle<ShaderTag>;
using PipelineHandle = Handle<PipelineTag>;
using RenderTargetHandle = Handle<RenderTargetTag>;
using SwapChainHandle = Handle<SwapChainTag>;
using FenceHandle = Handle<FenceTag>;

enum class ResourceState : std::uint32_t {
  Undefined,
  RenderTarget,
  DepthWrite,
  ShaderRead,
  CopySrc,
  CopyDst,
  Present,
};

enum class Backend {
  OpenGL,
};

enum class BufferUsage {
  Vertex,
  Index,
  Uniform,
};

enum class TextureFormat {
  RGBA8,
  RGBA16F,
  Depth24,
};

enum class Filter {
  Nearest,
  Linear,
};

enum class WrapMode {
  Repeat,
  ClampToEdge,
  ClampToBorder,
};

enum class ShaderFormat {
  GLSL,
  SPIRV,
};

enum class ShaderStage {
  Vertex,
  Fragment,
};

enum class PrimitiveTopology {
  Triangles,
  TriangleStrip,
};

enum class IndexFormat {
  UInt32,
};

enum class CullMode {
  None,
  Back,
  Front,
};

enum class BlendMode {
  None,
  Alpha,
  Additive,
  PremultipliedAlpha,
};

enum class VertexFormat {
  Float2,
  Float3,
  Float4,
};

struct BufferDesc {
  uint64_t size = 0;
  BufferUsage usage = BufferUsage::Vertex;
  bool dynamic = false;
};

struct TextureDesc {
  int width = 0;
  int height = 0;
  TextureFormat format = TextureFormat::RGBA8;
  bool sampled = true;
  bool renderTarget = false;
};

struct SamplerDesc {
  Filter minFilter = Filter::Nearest;
  Filter magFilter = Filter::Nearest;
  WrapMode wrapU = WrapMode::ClampToEdge;
  WrapMode wrapV = WrapMode::ClampToEdge;
  bool borderWhite = false;
};

struct ShaderStageDesc {
  ShaderStage stage = ShaderStage::Vertex;
  ShaderFormat format = ShaderFormat::GLSL;
  std::string source;
};

struct UniformBufferBindingDesc {
  std::string name;
  uint32_t slot = 0;
};

struct TextureBindingDesc {
  std::string name;
  uint32_t slot = 0;
};

struct ShaderDesc {
  std::vector<ShaderStageDesc> stages;
  std::vector<UniformBufferBindingDesc> uniformBuffers;
  std::vector<TextureBindingDesc> textures;
  uint32_t pushConstantSize = 0;
};

inline constexpr const char *PUSH_CONSTANT_BLOCK = "PushConstants";
inline constexpr uint32_t PUSH_CONSTANT_MAX_SIZE = 128;

struct VertexAttribute {
  uint32_t location = 0;
  VertexFormat format = VertexFormat::Float3;
  uint32_t offset = 0;
};

struct VertexLayout {
  uint32_t stride = 0;
  std::vector<VertexAttribute> attributes;
};

struct PipelineDesc {
  ShaderHandle shader;
  VertexLayout vertexLayout;
  PrimitiveTopology topology = PrimitiveTopology::Triangles;
  BlendMode blend = BlendMode::None;
  CullMode cull = CullMode::None;
  bool depthTest = false;
  bool depthWrite = false;
  TextureFormat colorFormat = TextureFormat::RGBA8;
  bool hasColor = true;
  bool hasDepth = false;
};

struct RenderTargetDesc {
  int width = 0;
  int height = 0;
  TextureFormat colorFormat = TextureFormat::RGBA8;
  bool hasColor = true;
  bool hasDepth = false;
  bool depthSampled = false;
};

struct ClearDesc {
  bool color = false;
  float r = 0.0f;
  float g = 0.0f;
  float b = 0.0f;
  float a = 1.0f;
  bool depth = false;
  float depthValue = 1.0f;
};

struct SwapChainDesc {
  void *nativeWindow = nullptr;
  int width = 0;
  int height = 0;
};

} // namespace celeste::rhi

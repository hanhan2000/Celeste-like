#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace celeste::rhi {

template <typename Tag> struct Handle {
  std::uint64_t id = 0;

  explicit operator bool() const { return this->id != 0; }
  bool operator==(const Handle &) const = default;
};

struct BufferTag {};
struct TextureTag {};
struct SamplerTag {};
struct ShaderTag {};
struct PipelineLayoutTag {};
struct PipelineTag {};
struct DescriptorSetLayoutTag {};
struct DescriptorSetTag {};
struct RenderTargetTag {};
struct SwapChainTag {};
struct FenceTag {};

using BufferHandle = Handle<BufferTag>;
using TextureHandle = Handle<TextureTag>;
using SamplerHandle = Handle<SamplerTag>;
using ShaderHandle = Handle<ShaderTag>;
using PipelineLayoutHandle = Handle<PipelineLayoutTag>;
using PipelineHandle = Handle<PipelineTag>;
using DescriptorSetLayoutHandle = Handle<DescriptorSetLayoutTag>;
using DescriptorSetHandle = Handle<DescriptorSetTag>;
using RenderTargetHandle = Handle<RenderTargetTag>;
using SwapChainHandle = Handle<SwapChainTag>;
using FenceHandle = Handle<FenceTag>;

enum class Backend {
  OpenGL,
};

enum class ResourceState : std::uint32_t {
  Undefined,
  RenderTarget,
  DepthWrite,
  ShaderRead,
  CopySrc,
  CopyDst,
  Present,
};

enum class BufferUsage : std::uint32_t {
  Vertex = 1u << 0,
  Index = 1u << 1,
  Uniform = 1u << 2,
  Storage = 1u << 3,
  TransferSrc = 1u << 4,
  TransferDst = 1u << 5,
};

constexpr BufferUsage operator|(BufferUsage a, BufferUsage b) {
  return static_cast<BufferUsage>(static_cast<std::uint32_t>(a) |
                                   static_cast<std::uint32_t>(b));
}

enum class MemoryAccess {
  DeviceLocal,
  HostVisible,
};

template <typename Enum>
constexpr bool hasFlag(Enum value, Enum flag) {
  return (static_cast<std::uint32_t>(value) &
          static_cast<std::uint32_t>(flag)) != 0;
}

struct BufferDesc {
  std::uint64_t size = 0;
  BufferUsage usage = BufferUsage::Vertex;
  MemoryAccess memory = MemoryAccess::DeviceLocal;
};

enum class TextureFormat {
  RGBA8,
  RGBA16F,
  Depth24,
};

enum class TextureUsage : std::uint32_t {
  Sampled = 1u << 0,
  RenderTarget = 1u << 1,
  DepthStencil = 1u << 2,
  TransferSrc = 1u << 3,
  TransferDst = 1u << 4,
};

constexpr TextureUsage operator|(TextureUsage a, TextureUsage b) {
  return static_cast<TextureUsage>(static_cast<std::uint32_t>(a) |
                                    static_cast<std::uint32_t>(b));
}

struct TextureDesc {
  int width = 0;
  int height = 0;
  TextureFormat format = TextureFormat::RGBA8;
  TextureUsage usage = TextureUsage::Sampled;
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

enum class ShaderStageMask : std::uint32_t {
  None = 0,
  Vertex = 1u << 0,
  Fragment = 1u << 1,
  AllGraphics = (1u << 0) | (1u << 1),
};

constexpr ShaderStageMask operator|(ShaderStageMask a, ShaderStageMask b) {
  return static_cast<ShaderStageMask>(static_cast<std::uint32_t>(a) |
                                      static_cast<std::uint32_t>(b));
}

struct ShaderStageDesc {
  ShaderStage stage = ShaderStage::Vertex;
  ShaderFormat format = ShaderFormat::GLSL;
  std::vector<std::uint8_t> bytecode;
  std::string entryPoint = "main";
};

struct ShaderDesc {
  std::vector<ShaderStageDesc> stages;
};

enum class DescriptorType {
  UniformBuffer,
  SampledTexture,
};

struct DescriptorBindingDesc {
  std::string name;
  std::uint32_t binding = 0;
  DescriptorType type = DescriptorType::UniformBuffer;
  ShaderStageMask stages = ShaderStageMask::AllGraphics;
  bool dynamicOffset = false;
};

struct DescriptorSetLayoutDesc {
  std::vector<DescriptorBindingDesc> bindings;
};

struct BufferBinding {
  BufferHandle buffer;
  std::uint64_t offset = 0;
  std::uint64_t size = 0;
};

struct TextureSamplerBinding {
  TextureHandle texture;
  SamplerHandle sampler;
};

using DescriptorValue = std::variant<BufferBinding, TextureSamplerBinding>;

struct DescriptorSetEntry {
  std::uint32_t binding = 0;
  DescriptorValue value;
};

struct DescriptorSetDesc {
  DescriptorSetLayoutHandle layout;
  std::vector<DescriptorSetEntry> entries;
};

struct PushConstantRangeDesc {
  std::string blockName;
  ShaderStageMask stages = ShaderStageMask::AllGraphics;
  std::uint32_t offset = 0;
  std::uint32_t size = 0;
};

struct PipelineLayoutDesc {
  std::vector<DescriptorSetLayoutHandle> setLayouts;
  std::optional<PushConstantRangeDesc> pushConstants;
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

enum class VertexInputRate {
  PerVertex,
  PerInstance,
};

struct VertexInputBinding {
  std::uint32_t binding = 0;
  std::uint32_t stride = 0;
  VertexInputRate inputRate = VertexInputRate::PerVertex;
};

struct VertexAttribute {
  std::uint32_t location = 0;
  std::uint32_t binding = 0;
  VertexFormat format = VertexFormat::Float3;
  std::uint32_t offset = 0;
};

struct VertexLayout {
  std::vector<VertexInputBinding> bindings;
  std::vector<VertexAttribute> attributes;
};

enum class LoadOp {
  Load,
  Clear,
  DontCare,
};

enum class StoreOp {
  Store,
  DontCare,
};

struct ClearColor {
  float r = 0.0f;
  float g = 0.0f;
  float b = 0.0f;
  float a = 1.0f;
};

struct RenderPassDesc {
  RenderTargetHandle target;

  LoadOp colorLoad = LoadOp::Clear;
  StoreOp colorStore = StoreOp::Store;
  ClearColor colorClear{};

  LoadOp depthLoad = LoadOp::Clear;
  StoreOp depthStore = StoreOp::Store;
  float depthClear = 1.0f;
};

struct RenderTargetLayout {
  bool hasColor = true;
  TextureFormat colorFormat = TextureFormat::RGBA8;
  bool hasDepth = false;
  TextureFormat depthFormat = TextureFormat::Depth24;
  std::uint32_t sampleCount = 1;
};

struct PipelineDesc {
  ShaderHandle shader;
  PipelineLayoutHandle layout;
  VertexLayout vertexLayout;
  PrimitiveTopology topology = PrimitiveTopology::Triangles;
  BlendMode blend = BlendMode::None;
  CullMode cull = CullMode::None;
  bool depthTest = false;
  bool depthWrite = false;
  RenderTargetLayout target;
};

struct RenderTargetDesc {
  int width = 0;
  int height = 0;
  TextureFormat colorFormat = TextureFormat::RGBA8;
  bool hasColor = true;
  bool hasDepth = false;
  TextureFormat depthFormat = TextureFormat::Depth24;
  bool depthSampled = false;
  std::uint32_t sampleCount = 1;
};

struct SamplerDesc {
  Filter minFilter = Filter::Nearest;
  Filter magFilter = Filter::Nearest;
  WrapMode wrapU = WrapMode::ClampToEdge;
  WrapMode wrapV = WrapMode::ClampToEdge;
  bool borderWhite = false;
};

struct SwapChainDesc {
  void *nativeWindow = nullptr;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  bool vsync = true;
};

} // namespace celeste::rhi

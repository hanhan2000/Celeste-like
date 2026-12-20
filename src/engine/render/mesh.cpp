#include "engine/render/mesh.h"

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

namespace celeste::render {

using namespace celeste::asset;

Mesh::~Mesh() { this->destroy(); }

bool Mesh::create(rhi::RenderDevice &device, const MeshData &data) {
  this->destroy();

  if (data.vertices.empty() || data.indices.empty())
    return false;

  this->device = &device;
  const rhi::BufferDesc vertexDesc{data.vertices.size() * sizeof(Vertex3D),
                                   rhi::BufferUsage::Vertex, false};
  this->vertexBuffer = device.createBuffer(vertexDesc, data.vertices.data());
  const rhi::BufferDesc indexDesc{data.indices.size() * sizeof(uint32_t),
                                  rhi::BufferUsage::Index, false};
  this->indexBuffer = device.createBuffer(indexDesc, data.indices.data());
  if (!this->vertexBuffer || !this->indexBuffer) {
    this->destroy();
    return false;
  }

  this->indexCount = static_cast<uint32_t>(data.indices.size());
  this->boundsMin = data.boundsMin;
  this->boundsMax = data.boundsMax;
  return true;
}

void Mesh::destroy() {
  if (this->device != nullptr) {
    if (this->indexBuffer)
      this->device->destroyBuffer(this->indexBuffer);
    if (this->vertexBuffer)
      this->device->destroyBuffer(this->vertexBuffer);
  }

  this->device = nullptr;
  this->vertexBuffer = {};
  this->indexBuffer = {};
  this->indexCount = 0;
}

void Mesh::draw(rhi::CommandList &commandList) const {
  if (!this->vertexBuffer || !this->indexBuffer || this->indexCount == 0)
    return;

  commandList.bindVertexBuffer(this->vertexBuffer);
  commandList.bindIndexBuffer(this->indexBuffer);
  commandList.drawIndexed(this->indexCount);
}

} // namespace celeste::render

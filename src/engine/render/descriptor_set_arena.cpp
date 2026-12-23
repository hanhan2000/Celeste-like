#include "engine/render/descriptor_set_arena.h"

namespace celeste::render {

void DescriptorSetArena::initialize(rhi::RenderDevice &device) {
  this->reset();
  this->device = &device;
}

void DescriptorSetArena::reset() {
  if (this->device != nullptr) {
    for (rhi::DescriptorSetHandle set : this->sets) {
      if (set)
        this->device->destroyDescriptorSet(set);
    }
  }
  this->sets.clear();
}

rhi::DescriptorSetHandle
DescriptorSetArena::create(const rhi::DescriptorSetDesc &desc) {
  if (this->device == nullptr)
    return {};

  const rhi::DescriptorSetHandle set = this->device->createDescriptorSet(desc);
  if (set)
    this->sets.push_back(set);
  return set;
}

} // namespace celeste::render

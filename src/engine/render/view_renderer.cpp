#include "engine/render/view_renderer.h"

namespace celeste::render {

ViewRendererRegistry::~ViewRendererRegistry() {
  this->destroyAll();
}

void ViewRendererRegistry::setDefault(
    std::unique_ptr<ViewRenderer> renderer) {
  if (this->defaultRenderer != nullptr)
    this->defaultRenderer->destroy();
  this->defaultRenderer = std::move(renderer);
}

bool ViewRendererRegistry::add(
    ViewRendererId id, std::unique_ptr<ViewRenderer> renderer) {
  if (!id || renderer == nullptr)
    return false;

  const auto found = this->renderers.find(id.id);
  if (found != this->renderers.end()) {
    if (found->second != nullptr)
      found->second->destroy();
    found->second = std::move(renderer);
    return true;
  }

  this->renderers.emplace(id.id, std::move(renderer));
  return true;
}

ViewRenderer *ViewRendererRegistry::find(ViewRendererId id) const {
  if (!id)
    return this->defaultRenderer.get();

  const auto found = this->renderers.find(id.id);
  if (found != this->renderers.end())
    return found->second.get();
  return nullptr;
}

ViewRenderer *ViewRendererRegistry::getDefault() const {
  return this->defaultRenderer.get();
}

void ViewRendererRegistry::destroyAll() {
  for (auto &entry : this->renderers) {
    if (entry.second != nullptr)
      entry.second->destroy();
  }
  this->renderers.clear();

  if (this->defaultRenderer != nullptr)
    this->defaultRenderer->destroy();
  this->defaultRenderer.reset();
}

}

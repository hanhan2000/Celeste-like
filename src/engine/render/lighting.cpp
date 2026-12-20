#include "engine/render/lighting.h"

#include "engine/render/render_space.h"

namespace celeste::render {

DirectionalLight::~DirectionalLight() { this->detach(); }

void DirectionalLight::attach(RenderSpace &space) {
  if (this->space == &space)
    return;

  this->detach();
  this->space = &space;
  space.addLight(this);
}

void DirectionalLight::detach() {
  if (this->space == nullptr)
    return;

  this->space->removeLight(this);
  this->space = nullptr;
}

} // namespace celeste::render

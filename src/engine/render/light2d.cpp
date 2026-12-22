#include "engine/render/light2d.h"

#include "engine/render/canvas_space.h"

#include <cstddef>

namespace celeste::render {

PointLight2D::~PointLight2D() { this->detach(); }

void PointLight2D::attach(CanvasSpace &space) {
  if (this->space == &space)
    return;

  this->detach();
  this->space = &space;
  space.addLight(this);
}

void PointLight2D::detach() {
  if (this->space == nullptr)
    return;

  this->space->removeLight(this);
  this->space = nullptr;
}

LightOccluder2D::~LightOccluder2D() { this->detach(); }

void LightOccluder2D::attach(CanvasSpace &space) {
  if (this->space == &space)
    return;

  this->detach();
  this->space = &space;
  space.addOccluder(this);
}

void LightOccluder2D::detach() {
  if (this->space == nullptr)
    return;

  this->space->removeOccluder(this);
  this->space = nullptr;
}

void LightOccluder2D::addPolygon(std::span<const math::Vec2> points) {
  if (points.size() < 2)
    return;

  for (std::size_t i = 0; i < points.size(); i++)
    this->edges.push_back({points[i], points[(i + 1) % points.size()]});
}

}

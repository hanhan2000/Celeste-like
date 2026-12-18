#pragma once

#include "engine/physics/physics.h"
#include "engine/render/paint.h"
#include "engine/render/render_frame.h"

class Scene {
public:
  virtual void open() = 0;

  virtual void update(double dt) = 0;

  virtual void present(const RenderFrame &frame) = 0;

  virtual void render(Paint &paint) = 0;
};

class TitleScene : public Scene {
protected:
  Physics3D physics3D;

public:
  void open() override;

  void update(double dt) override;
};

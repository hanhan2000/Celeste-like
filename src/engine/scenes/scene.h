#pragma once

#include "engine/render/paint.h"

class Scene {
public:
  virtual void open() {}

  virtual void update(Paint &paint) {}
};

class TitleScene : public Scene {
public:
  void open() override;
};

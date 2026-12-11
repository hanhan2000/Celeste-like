#pragma once

#include "engine/asset/map_asset.h"
#include "engine/asset/texture.h"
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

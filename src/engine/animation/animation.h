#pragma once

#include "engine/render/texture.h"

#include <memory>
#include <string>
#include <vector>

namespace celeste::animation {

class Frame {
protected:
  float in = 0.0f;
  float out = 0.0f;

  render::Subtexture subtexture;

public:
  virtual ~Frame() = default;

  Frame(float in, float out, render::Subtexture subtexture)
      : in(in), out(out), subtexture(subtexture) {}

  render::Subtexture getSubtexture() const { return this->subtexture; }

  float getIn() const { return this->in; }

  float getOut() const { return this->out; }
};

class Animation : public asset::Asset {
protected:
  std::vector<std::unique_ptr<Frame>> frames;

  bool loop = false;

public:
  static constexpr const char *TYPE_NAME = "animation";

  virtual ~Animation() = default;

  virtual const Frame *getFrame(float time) const;

  int getFrameIndex(float time) const;

  virtual float getDuration() const;

  bool isLoop() const;
};

} // namespace celeste::animation

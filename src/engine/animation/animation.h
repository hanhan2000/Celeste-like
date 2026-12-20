#pragma once

#include "engine/asset/texture.h"

#include <memory>
#include <string>
#include <vector>

namespace celeste::animation {

class Frame {
protected:
  float in = 0.0f;
  float out = 0.0f;

  asset::Subtexture subtexture;

public:
  virtual ~Frame() = default;

  Frame(float in, float out, asset::Subtexture subtexture)
      : in(in), out(out), subtexture(subtexture) {}

  asset::Subtexture getSubtexture() const { return this->subtexture; }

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

  virtual float getDuration() const;

  bool isLoop() const;
};

} // namespace celeste::animation

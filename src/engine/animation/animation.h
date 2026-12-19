#pragma once

#include "engine/asset/texture.h"

#include <memory>
#include <string>
#include <vector>

class Frame {
protected:
  float in = 0.0f;
  float out = 0.0f;

  Subtexture subtexture;

public:
  virtual ~Frame() = default;

  Frame(float in, float out, Subtexture subtexture)
      : in(in), out(out), subtexture(subtexture) {}

  Subtexture getSubtexture() const { return this->subtexture; }

  float getIn() const { return this->in; }

  float getOut() const { return this->out; }
};

class Animation : public Asset {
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

class SimpleAnimation : public Animation {
private:
  std::shared_ptr<Texture> texture;

public:
  SimpleAnimation() = default;
  ~SimpleAnimation() override = default;

  bool load(AssetManager &assetManager, const std::string &path) override;
};

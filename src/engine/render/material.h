#pragma once

#include "engine/asset/asset.h"
#include "engine/asset/texture.h"
#include "engine/render/color.h"
#include "engine/render/render_state.h"
#include "engine/render/shader.h"

#include <memory>

class Material : public Asset {
public:
  static constexpr const char *TYPE_NAME = "material";

private:
  Shader shader;
  RenderState state;
  Color baseColor{Color::WHITE};
  std::shared_ptr<Texture> baseColorTexture;
  bool flipTextureV = false;
  bool textureSRGB = false;
  bool linearFilter = false;
  bool repeatTexture = false;

public:
  Material() = default;
  ~Material() override = default;

  Material(const Material &) = delete;
  Material &operator=(const Material &) = delete;

  bool load(AssetManager &assetManager, const std::string &path) override;

  void bind() const;

  const Shader &getShader() const { return this->shader; }
  const RenderState &getRenderState() const { return this->state; }
  const Color &getBaseColor() const { return this->baseColor; }
};

#pragma once

#include "engine/asset/asset.h"
#include "engine/render/color.h"
#include "engine/render/render_resource_id.h"
#include "engine/render/render_state.h"
#include "engine/render/texture.h"

#include <memory>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::render {

class RenderResourceApi;
struct MaterialDesc;

class Material : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "material";

private:
  RenderResourceApi *resources = nullptr;
  MaterialResourceId resourceId;
  RenderState state;
  Color baseColor{Color::WHITE};
  std::shared_ptr<Texture> baseColorTexture;

public:
  Material() = default;
  ~Material() override;

  Material(const Material &) = delete;
  Material &operator=(const Material &) = delete;

  bool create(asset::AssetManager &assetManager,
              RenderResourceApi &resources, const MaterialDesc &desc);

  MaterialResourceId getRenderResourceId() const {
    return this->resourceId;
  }

  const RenderState &getRenderState() const { return this->state; }
  const Color &getBaseColor() const { return this->baseColor; }
};

} // namespace celeste::render

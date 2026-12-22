#pragma once

#include "engine/render/render_extension.h"
#include "engine/service/service.h"

namespace celeste::game {

class GameRenderers final : public service::Service {
public:
  render::ViewRendererId world;
};

}

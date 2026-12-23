#pragma once

#include <set>
#include <string>
#include <string_view>

namespace celeste::game {

struct BackdropContext {
  std::string_view levelName;
  const std::set<std::string> *flags = nullptr;
  bool transitioning = false;
  bool dreaming = false;
  float cameraX = 0.0f;
};

} // namespace celeste::game

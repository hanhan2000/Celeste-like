#pragma once

#include <cstdint>

namespace celeste::game {

constexpr std::uint32_t LayerWorld = 1u << 0;
constexpr std::uint32_t LayerPlayer = 1u << 1;
constexpr std::uint32_t LayerObstacle = 1u << 2;
constexpr std::uint32_t LayerDynamic = 1u << 3;

} // namespace celeste::game

#pragma once

#include <cstddef>

namespace celeste::render {

inline constexpr std::size_t MAX_FRAMES_IN_FLIGHT = 2;
// 主线程同一时刻最多提交一个尚未呈现的帧包。
inline constexpr std::size_t MAX_PENDING_FRAME_PACKETS = 1;

} // namespace celeste::render

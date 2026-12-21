#pragma once

namespace celeste::game {

// GameScene 创建的渲染层索引；引擎只认层索引，不认这些语义名称。
enum class GameRenderLayer : int {
  Background = 0,
  Gameplay = 1,
  Foreground = 2,
};

} // namespace celeste::game

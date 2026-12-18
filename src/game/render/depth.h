#pragma once

enum class GameDepth : int {
  BackdropBackground = 20000,
  MapBackgroundTerrain = 10000,
  MapBackgroundDecals = 9000,
  BackgroundParticles = 8000,
  WireBelow = 2000,
  Lamp = 5,
  Player = 0,
  FrontParticles = -8000,
  WireAbove = -8500,
  MapForegroundTerrain = -10000,
  MapForegroundDecals = -10500,
  SnowWall = -10501,
  ForegroundParticles = -50000,
  BackdropForeground = -1000000,
};

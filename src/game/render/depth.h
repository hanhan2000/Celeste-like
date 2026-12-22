#pragma once

namespace celeste::game {

constexpr int PlayerRenderOrder = 100000000;
constexpr int FrontOfPlayerRenderOrder = PlayerRenderOrder + 1;

enum class GameDepth : int {
  BackdropBackground = 20000,
  MapBackgroundTerrain = 10000,
  MapBackgroundDecals = 9000,
  BackgroundParticles = 8000,
  WireBelow = 2000,
  Lamp = 5,
  CarBarrierBack = 5,
  CarWheels = 3,
  CarBody = 1,
  NPC = 2,
  Player = 0,
  GrannyHahaha = -10001,
  CarBarrierFront = -10,
  FrontParticles = -8000,
  WireAbove = -8500,
  FlutterBird = -9999,
  MapForegroundTerrain = -10000,
  FlutterBirdFlying = -10001,
  Pavement = -10001,
  MapForegroundDecals = -10500,
  SnowWall = -10501,
  Bridge = -10502,
  ForegroundParticles = -50000,
  PlayerDeathEffect = -1000000,
  BackdropForeground = -1000000,
};

} // namespace celeste::game

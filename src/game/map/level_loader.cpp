#include "game/map/level_loader.h"

#include "game/asset/level_asset.h"
#include "game/entity/bird_npc.h"
#include "game/entity/bridge/bridge.h"
#include "game/entity/checkpoint.h"
#include "game/entity/decorator/flutter_bird.h"
#include "game/entity/decorator/lamp.h"
#include "game/entity/decorator/wire.h"
#include "game/entity/npc00_granny.h"
#include "game/entity/obstacle/snow_wall.h"
#include "game/entity/vehicle/car.h"
#include "game/map/level.h"

#include <string>
#include <unordered_map>

namespace celeste::game {

namespace {

using SpawnFunction = void (*)(Level &, const EntityData &);

const std::unordered_map<std::string, SpawnFunction> &spawnFunctions() {
  static const std::unordered_map<std::string, SpawnFunction> functions = {
      {"introCar", &Car::spawn},
      {"introCrusher", &SnowWall::spawn},
      {"bird", &BirdNPC::spawn},
      {"bridge", &Bridge::spawn},
      {"flutterbird", &FlutterBird::spawn},
      {"lamp", &Lamp::spawn},
      {"wire", &Wire::spawn},
      {"npc", &NPC00Granny::spawn},
      {"checkpoint", &Checkpoint::spawn},
  };

  return functions;
}

} // namespace

void LevelLoader::spawn(Level &level) {
  for (const EntityData &data : level.getAsset().getEntities()) {
    if (data.name == "player")
      continue;

    const auto it = spawnFunctions().find(data.name);
    if (it == spawnFunctions().end())
      continue;

    it->second(level, data);
  }
}

} // namespace celeste::game

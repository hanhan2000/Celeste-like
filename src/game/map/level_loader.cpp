#include "game/map/level_loader.h"

#include "game/asset/level_asset.h"
#include "game/entity/npc/bird_npc.h"
#include "game/entity/bridge/bridge.h"
#include "game/entity/checkpoint.h"
#include "game/entity/decorator/flutter_bird.h"
#include "game/entity/decorator/lamp.h"
#include "game/entity/decorator/overlay_wall.h"
#include "game/entity/decorator/wire.h"
#include "game/entity/decorator/bonfire.h"
#include "game/entity/decorator/memorial.h"
#include "game/entity/decorator/light_beam.h"
#include "game/entity/decorator/forsaken_city_satellite.h"
#include "game/entity/collectible/strawberry.h"
#include "game/entity/collectible/cassette.h"
#include "game/entity/npc/npc00_granny.h"
#include "game/entity/npc/npc01_theo.h"
#include "game/entity/obstacle/snow_wall.h"
#include "game/entity/obstacle/spikes.h"
#include "game/entity/obstacle/jump_thru.h"
#include "game/entity/obstacle/spring.h"
#include "game/entity/obstacle/refill.h"
#include "game/entity/obstacle/dash_block.h"
#include "game/entity/obstacle/crumble_block.h"
#include "game/entity/obstacle/zip_mover.h"
#include "game/entity/obstacle/falling_block.h"
#include "game/entity/obstacle/cassette_block.h"
#include "game/entity/obstacle/cassette_block_manager.h"
#include "game/entity/vehicle/car.h"
#include "game/map/room.h"
#include "game/map/trigger.h"

#include <string>
#include <unordered_map>

namespace celeste::game {

namespace {

using SpawnFunction = void (*)(Room &, const EntityData &);

void spawnNpc(Room &room, const EntityData &data) {
  const std::string npc = data.getString("npc");
  if (npc == "granny_00_house")
    NPC00Granny::spawn(room, data);
  else if (npc == "theo_01_campfire")
    NPC01Theo::spawn(room, data);
}

const std::unordered_map<std::string, SpawnFunction> &spawnFunctions() {
  static const std::unordered_map<std::string, SpawnFunction> functions = {
      {"introCar", &Car::spawn},
      {"introCrusher", &SnowWall::spawn},
      {"bird", &BirdNPC::spawn},
      {"bridge", &Bridge::spawn},
      {"flutterbird", &FlutterBird::spawn},
      {"lamp", &Lamp::spawn},
      {"wire", &Wire::spawn},
      {"npc", &spawnNpc},
      {"checkpoint", &Checkpoint::spawn},
      {"spikesUp", &Spikes::spawn},
      {"spikesDown", &Spikes::spawn},
      {"spikesLeft", &Spikes::spawn},
      {"spikesRight", &Spikes::spawn},
      {"jumpThru", &JumpThru::spawn},
      {"spring", &Spring::spawn},
      {"refill", &Refill::spawn},
      {"dashBlock", &DashBlock::spawn},
      {"crumbleBlock", &CrumbleBlock::spawn},
      {"zipMover", &ZipMover::spawn},
      {"fallingBlock", &FallingBlock::spawn},
      {"fakeWall", &FakeWall::spawn},
      {"coverupWall", &CoverupWall::spawn},
      {"cassetteBlock", &CassetteBlock::spawn},
      {"strawberry", &Strawberry::spawn},
      {"goldenBerry", &Strawberry::spawn},
      {"memorialTextController", &Strawberry::spawn},
      {"cassette", &Cassette::spawn},
      {"bonfire", &Bonfire::spawn},
      {"memorial", &Memorial::spawn},
      {"lightbeam", &LightBeam::spawn},
      {"birdForsakenCityGem", &ForsakenCitySatellite::spawn},
  };

  return functions;
}

} // namespace

void LevelLoader::spawn(Room &room) {
  for (const EntityData &data : room.getAsset().getEntities()) {
    if (data.name == "player")
      continue;

    const auto it = spawnFunctions().find(data.name);
    if (it == spawnFunctions().end())
      continue;

    it->second(room, data);
  }

  for (Spikes *spikes : room.getEntities<Spikes>())
    spikes->attachToPlatform(room);

  for (const TriggerData &data : room.getAsset().getTriggers()) {
    std::unique_ptr<Trigger> trigger = createTrigger(room, data);
    if (trigger != nullptr)
      room.addTrigger(std::move(trigger));
  }

  if (!room.getEntities<CassetteBlock>().empty())
    room.spawn<CassetteBlockManager>(room);
}

} // namespace celeste::game

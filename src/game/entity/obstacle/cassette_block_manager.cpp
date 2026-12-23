#include "game/entity/obstacle/cassette_block_manager.h"

#include "engine/physics/body2d.h"
#include "game/audio/sfx.h"
#include "game/entity/obstacle/cassette_block.h"
#include "game/entity/player/player.h"
#include "game/map/room.h"

#include <algorithm>

namespace celeste::game {

namespace {

constexpr float BEAT_SECONDS = 1.0f / 6.0f;
constexpr int BEATS_PER_SWITCH = 8;

} // namespace

CassetteBlockManager::CassetteBlockManager(Room &room) : room(room) {
  for (CassetteBlock *block : this->room.getEntities<CassetteBlock>())
    this->maxIndex = std::max(this->maxIndex, block->getIndex() + 1);

  this->applyIndex(0);
}

bool CassetteBlockManager::applyIndex(int index) {
  const Player *player = this->room.getScene().findFirst<Player>();
  if (player != nullptr) {
    const physics::AABB2D playerBounds = player->getBody()->getBounds();
    for (CassetteBlock *block : this->room.getEntities<CassetteBlock>()) {
      if (block->getIndex() == index &&
          block->getBody()->getBounds().overlaps(playerBounds))
        return false;
    }
  }

  for (CassetteBlock *block : this->room.getEntities<CassetteBlock>())
    block->setActive(block->getIndex() == index);
  this->currentIndex = index;
  return true;
}

void CassetteBlockManager::update(float dt) {
  this->beatTimer += dt;
  const float interval =
      static_cast<float>(BEATS_PER_SWITCH) * BEAT_SECONDS;
  if (this->beatTimer < interval)
    return;

  const int next = (this->currentIndex + 1) % this->maxIndex;
  if (!this->applyIndex(next))
    return;

  this->beatTimer -= interval;
  playSfx(this->room.getScene(),
          "audio/sfx/general/cassetteblock_switch.ogg");
}

} // namespace celeste::game

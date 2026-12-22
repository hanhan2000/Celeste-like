#include "game/session/level_state_restorer.h"

#include "game/entity/restorable_entity.h"
#include "game/event/room_activated.h"
#include "game/map/room.h"
#include "game/save/save.h"
#include "game/save/save_manager.h"

namespace celeste::game {

LevelStateRestorer::LevelStateRestorer(SaveManager *saves,
                                       event::EventManager &events)
    : saves(saves) {
  this->subscriptions.push_back(events.subscribe<RoomActivatedEvent>(
      [this](const RoomActivatedEvent &event) {
        Save *save = this->activeSave();
        if (save == nullptr)
          return;

        for (RestorableEntity *entity :
             event.getRoom().getEntities<RestorableEntity>())
          entity->restoreFromSave(save->getProgress());
      }));
}

LevelStateRestorer::~LevelStateRestorer() {
  this->subscriptions.clear();
}

Save *LevelStateRestorer::activeSave() const {
  if (this->saves == nullptr)
    return nullptr;

  return this->saves->getActive();
}

} // namespace celeste::game

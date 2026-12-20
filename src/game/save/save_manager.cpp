#include "game/save/save_manager.h"

#include <utility>

namespace celeste::game {

SaveManager::SaveManager(std::filesystem::path directory)
    : store(std::move(directory)) {}

SaveLoadResult SaveManager::load(int slot) {
  SaveLoadResult result = this->store.load(slot);
  if (result.status != SaveLoadStatus::Loaded) {
    this->activeSlot = -1;
    this->data = SaveData{};
    return result;
  }

  this->data = result.data;
  this->activeSlot = slot;
  return result;
}

void SaveManager::startNew(int slot) {
  this->data = SaveData{};
  this->activeSlot = slot;
}

bool SaveManager::save() {
  if (this->activeSlot < 0)
    return false;
  return this->store.save(this->activeSlot, this->data);
}

bool SaveManager::deleteSlot(int slot) {
  if (slot == this->activeSlot) {
    this->activeSlot = -1;
    this->data = SaveData{};
  }
  return this->store.remove(slot);
}

} // namespace celeste::game

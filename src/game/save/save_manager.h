#pragma once

#include "engine/service/service.h"
#include "game/save/save_data.h"
#include "game/save/save_store.h"

#include <filesystem>

namespace celeste::game {

class SaveManager : public service::Service {
private:
  SaveStore store;
  SaveData data;
  int activeSlot = -1;

public:
  explicit SaveManager(std::filesystem::path directory);

  SaveLoadResult load(int slot);
  void startNew(int slot);
  bool save();
  bool deleteSlot(int slot);

  bool isActive() const { return this->activeSlot >= 0; }
  int getActiveSlot() const { return this->activeSlot; }
  SaveData &getData() { return this->data; }
  const SaveData &getData() const { return this->data; }
};

} // namespace celeste::game

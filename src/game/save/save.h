#pragma once

#include "game/save/save_data.h"
#include "game/save/save_progress.h"

#include <string>

namespace celeste::game {

struct SaveSettings {
  bool assistMode = false;
  bool variantMode = false;
};

class Save {
private:
  friend class SaveManager;

  std::string playerName;
  SaveSettings settings;
  SaveProgress progress;

  explicit Save(SaveData saveData);
  SaveData toData() const;

public:
  explicit Save(const NewSaveSettings &settings = {});

  const std::string &getPlayerName() const;
  const SaveSettings &getSettings() const;
  void applySettings(const SaveSettings &settings);

  SaveProgress &getProgress();
  const SaveProgress &getProgress() const;
};

} // namespace celeste::game

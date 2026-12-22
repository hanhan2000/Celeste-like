#include "game/save/save.h"

#include <utility>

namespace celeste::game {

Save::Save(const NewSaveSettings &settings)
    : playerName(settings.playerName.empty() ? std::string(DEFAULT_PLAYER_NAME)
                                             : settings.playerName),
      settings{settings.assistMode, settings.variantMode} {}

Save::Save(SaveData saveData)
    : playerName(std::move(saveData.playerName)),
      settings{saveData.assistMode, saveData.variantMode},
      progress(std::move(saveData.lastArea),
               std::move(saveData.unlockedMaps), std::move(saveData.maps),
               std::move(saveData.currentSession)) {}

const std::string &Save::getPlayerName() const { return this->playerName; }

const SaveSettings &Save::getSettings() const { return this->settings; }

void Save::applySettings(const SaveSettings &settings) {
  this->settings = settings;
}

SaveProgress &Save::getProgress() { return this->progress; }

const SaveProgress &Save::getProgress() const { return this->progress; }

SaveData Save::toData() const {
  SaveData saveData;
  saveData.playerName = this->playerName;
  saveData.assistMode = this->settings.assistMode;
  saveData.variantMode = this->settings.variantMode;
  saveData.lastArea = this->progress.lastArea;
  saveData.unlockedMaps = this->progress.unlockedMaps;
  saveData.maps = this->progress.maps;
  saveData.currentSession = this->progress.currentSession;
  return saveData;
}

} // namespace celeste::game

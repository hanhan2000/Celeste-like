#pragma once

#include "game/save/save_data.h"

#include <filesystem>

namespace celeste::game {

enum class SaveLoadStatus {
  Loaded,
  NotFound,
  Corrupted,
  UnsupportedVersion,
  IoError,
};

struct SaveLoadResult {
  SaveLoadStatus status = SaveLoadStatus::NotFound;
  bool usedBackup = false;
  SaveData data;
};

class SaveStore {
private:
  std::filesystem::path directory;

  std::filesystem::path getPath(int slot) const;
  std::filesystem::path getBackupPath(int slot) const;
  std::filesystem::path getTempPath(int slot) const;

public:
  explicit SaveStore(std::filesystem::path directory);

  SaveLoadResult load(int slot) const;
  bool save(int slot, const SaveData &save) const;
  bool remove(int slot) const;
};

} // namespace celeste::game

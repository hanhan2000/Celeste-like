#include "game/save/save_store.h"

#include "game/save/save_codec.h"

#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <utility>

namespace celeste::game {

namespace {

enum class ReadStatus {
  Loaded,
  Missing,
  Corrupted,
  UnsupportedVersion,
  IoError,
};

ReadStatus readSaveFile(const std::filesystem::path &path, SaveData &save) {
  std::error_code error;
  if (!std::filesystem::exists(path, error)) {
    if (error)
      return ReadStatus::IoError;
    return ReadStatus::Missing;
  }

  std::ifstream stream(path, std::ios::binary);
  if (!stream.is_open())
    return ReadStatus::IoError;

  const std::string text((std::istreambuf_iterator<char>(stream)),
                         std::istreambuf_iterator<char>());
  if (stream.bad())
    return ReadStatus::IoError;

  switch (decodeSave(text, save)) {
  case SaveDecodeStatus::Ok:
    return ReadStatus::Loaded;
  case SaveDecodeStatus::Malformed:
    return ReadStatus::Corrupted;
  case SaveDecodeStatus::UnsupportedVersion:
    return ReadStatus::UnsupportedVersion;
  }
  return ReadStatus::Corrupted;
}

} // namespace

SaveStore::SaveStore(std::filesystem::path directory)
    : directory(std::move(directory)) {}

std::filesystem::path SaveStore::getPath(int slot) const {
  return this->directory / ("slot_" + std::to_string(slot) + ".json");
}

std::filesystem::path SaveStore::getBackupPath(int slot) const {
  return this->directory / ("slot_" + std::to_string(slot) + ".json.bak");
}

std::filesystem::path SaveStore::getTempPath(int slot) const {
  return this->directory / ("slot_" + std::to_string(slot) + ".json.tmp");
}

SaveLoadResult SaveStore::load(int slot) const {
  SaveLoadResult result;
  if (!isValidSaveSlot(slot)) {
    result.status = SaveLoadStatus::NotFound;
    return result;
  }

  const ReadStatus mainStatus = readSaveFile(this->getPath(slot), result.data);
  if (mainStatus == ReadStatus::Loaded) {
    result.status = SaveLoadStatus::Loaded;
    return result;
  }
  if (mainStatus == ReadStatus::UnsupportedVersion) {
    result.status = SaveLoadStatus::UnsupportedVersion;
    return result;
  }
  if (mainStatus == ReadStatus::IoError) {
    result.status = SaveLoadStatus::IoError;
    return result;
  }

  const ReadStatus backupStatus =
      readSaveFile(this->getBackupPath(slot), result.data);
  if (backupStatus == ReadStatus::Loaded) {
    result.status = SaveLoadStatus::Loaded;
    result.usedBackup = true;
    return result;
  }
  if (backupStatus == ReadStatus::UnsupportedVersion) {
    result.status = SaveLoadStatus::UnsupportedVersion;
    return result;
  }
  if (backupStatus == ReadStatus::IoError) {
    result.status = SaveLoadStatus::IoError;
    return result;
  }
  if (mainStatus == ReadStatus::Corrupted ||
      backupStatus == ReadStatus::Corrupted)
    result.status = SaveLoadStatus::Corrupted;
  else
    result.status = SaveLoadStatus::NotFound;
  return result;
}

bool SaveStore::save(int slot, const SaveData &save) const {
  if (!isValidSaveSlot(slot))
    return false;

  std::error_code error;
  std::filesystem::create_directories(this->directory, error);
  if (error)
    return false;

  const std::filesystem::path target = this->getPath(slot);
  const std::filesystem::path backup = this->getBackupPath(slot);
  const std::filesystem::path temp = this->getTempPath(slot);

  {
    std::ofstream stream(temp, std::ios::binary | std::ios::trunc);
    if (!stream.is_open())
      return false;

    const std::string text = encodeSave(save);
    stream.write(text.data(), static_cast<std::streamsize>(text.size()));
    stream.close();
    if (stream.fail()) {
      std::filesystem::remove(temp, error);
      return false;
    }
  }

  SaveData verified;
  if (readSaveFile(temp, verified) != ReadStatus::Loaded) {
    std::filesystem::remove(temp, error);
    return false;
  }

  const bool targetExists = std::filesystem::exists(target, error);
  if (error) {
    std::filesystem::remove(temp, error);
    return false;
  }

  if (targetExists) {
    SaveData previous;
    const ReadStatus previousStatus = readSaveFile(target, previous);
    if (previousStatus == ReadStatus::UnsupportedVersion ||
        previousStatus == ReadStatus::IoError) {
      std::filesystem::remove(temp, error);
      return false;
    }

    // 只有旧正式存档有效时才更新备份，避免把唯一有效备份覆盖成损坏文件
    if (previousStatus == ReadStatus::Loaded) {
      std::filesystem::copy_file(
          target, backup, std::filesystem::copy_options::overwrite_existing,
          error);
      if (error) {
        std::filesystem::remove(temp, error);
        return false;
      }
    }
  }

  std::filesystem::rename(temp, target, error);
  if (error) {
    std::filesystem::remove(temp, error);
    return false;
  }
  return true;
}

bool SaveStore::remove(int slot) const {
  if (!isValidSaveSlot(slot))
    return false;

  std::error_code error;
  std::filesystem::remove(this->getPath(slot), error);
  if (error)
    return false;

  std::filesystem::remove(this->getBackupPath(slot), error);
  if (error)
    return false;

  std::filesystem::remove(this->getTempPath(slot), error);
  return !error;
}

} // namespace celeste::game

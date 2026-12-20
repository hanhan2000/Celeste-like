#pragma once

#include "game/save/save_data.h"

#include <string>
#include <string_view>

namespace celeste::game {

enum class SaveDecodeStatus {
  Ok,
  Malformed,
  UnsupportedVersion,
};

std::string encodeSave(const SaveData &save);
SaveDecodeStatus decodeSave(std::string_view text, SaveData &save);

} // namespace celeste::game

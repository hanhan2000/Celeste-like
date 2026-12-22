#include "game/save/save_codec.h"

#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>

namespace celeste::game {

namespace {

using Json = nlohmann::ordered_json;

bool readString(const Json &object, const char *key, std::string &value) {
  if (!object.contains(key))
    return true;
  if (!object.at(key).is_string())
    return false;

  value = object.at(key).get<std::string>();
  return true;
}

bool readBool(const Json &object, const char *key, bool &value) {
  if (!object.contains(key))
    return true;
  if (!object.at(key).is_boolean())
    return false;

  value = object.at(key).get<bool>();
  return true;
}

bool readStringSet(const Json &object, const char *key,
                   std::set<std::string> &values) {
  if (!object.contains(key))
    return true;
  if (!object.at(key).is_array())
    return false;

  values.clear();
  for (const Json &item : object.at(key)) {
    if (!item.is_string())
      return false;

    const std::string value = item.get<std::string>();
    if (value.empty())
      return false;

    values.insert(value);
  }
  return true;
}

bool readMaps(const Json &object, std::map<std::string, MapStats> &maps) {
  if (!object.contains("maps"))
    return true;
  if (!object.at("maps").is_object())
    return false;

  maps.clear();
  for (const auto &[key, value] : object.at("maps").items()) {
    if (key.empty() || !value.is_object())
      return false;

    MapStats stats;
    stats.completed = value.value("completed", false);
    stats.deaths = value.value("deaths", 0);
    stats.playTimeSeconds = value.value("playTimeSeconds", 0.0);

    if (stats.deaths < 0 || !std::isfinite(stats.playTimeSeconds) ||
        stats.playTimeSeconds < 0.0)
      return false;
    if (!readStringSet(value, "checkpoints", stats.checkpoints))
      return false;
    if (!readStringSet(value, "strawberries", stats.strawberries))
      return false;
    if (!readBool(value, "cassette", stats.cassette) ||
        !readBool(value, "goldenBerry", stats.goldenBerry) ||
        !readBool(value, "crystalHeart", stats.crystalHeart))
      return false;

    maps.emplace(key, stats);
  }
  return true;
}

bool readSession(const Json &root, std::optional<SaveSession> &session) {
  if (!root.contains("currentSession"))
    return true;

  const Json &value = root.at("currentSession");
  if (value.is_null()) {
    session.reset();
    return true;
  }
  if (!value.is_object())
    return false;

  SaveSession parsed;
  if (!readString(value, "mapKey", parsed.mapKey) ||
      !readString(value, "level", parsed.level))
    return false;

  if (value.contains("inArea")) {
    if (!value.at("inArea").is_boolean())
      return false;
    parsed.inArea = value.at("inArea").get<bool>();
  }

  if (!readStringSet(value, "flags", parsed.flags))
    return false;

  if (parsed.mapKey.empty())
    return false;

  session = std::move(parsed);
  return true;
}

bool readV1(const Json &root, SaveData &save) {
  std::string currentMap = DEFAULT_MAP_ID;
  std::string currentLevel;

  if (!readString(root, "playerName", save.playerName) ||
      !readString(root, "currentMap", currentMap) ||
      !readString(root, "currentLevel", currentLevel) ||
      !readStringSet(root, "unlockedMaps", save.unlockedMaps) ||
      !readMaps(root, save.maps))
    return false;

  if (currentMap.empty())
    return false;

  save.lastArea = currentMap;

  SaveSession session;
  session.mapKey = currentMap;
  session.level = currentLevel;
  session.inArea = true;
  save.currentSession = std::move(session);
  return true;
}

bool readV2(const Json &root, SaveData &save) {
  std::optional<SaveSession> session;
  if (!readString(root, "playerName", save.playerName) ||
      !readString(root, "lastArea", save.lastArea) ||
      !readStringSet(root, "unlockedMaps", save.unlockedMaps) ||
      !readMaps(root, save.maps) ||
      !readSession(root, session))
    return false;

  save.currentSession = std::move(session);
  return true;
}

bool readV3(const Json &root, SaveData &save) {
  if (!readV2(root, save))
    return false;

  return readBool(root, "assistMode", save.assistMode) &&
         readBool(root, "variantMode", save.variantMode);
}

bool readV4(const Json &root, SaveData &save) { return readV3(root, save); }

void normalizeSave(SaveData &save) {
  if (save.lastArea.empty())
    save.lastArea = DEFAULT_MAP_ID;

  save.unlockedMaps.insert(DEFAULT_MAP_ID);
  save.unlockedMaps.insert(save.lastArea);
  save.maps.try_emplace(DEFAULT_MAP_ID);
  save.maps.try_emplace(save.lastArea);

  if (!save.currentSession)
    return;

  if (save.currentSession->mapKey.empty())
    save.currentSession->mapKey = save.lastArea;

  save.unlockedMaps.insert(save.currentSession->mapKey);
  save.maps.try_emplace(save.currentSession->mapKey);
}

} // namespace

std::string encodeSave(const SaveData &save) {
  Json root;
  root["schemaVersion"] = SAVE_SCHEMA_VERSION;
  root["playerName"] = save.playerName;
  root["assistMode"] = save.assistMode;
  root["variantMode"] = save.variantMode;
  root["lastArea"] = save.lastArea;

  root["unlockedMaps"] = Json::array();
  for (const std::string &map : save.unlockedMaps)
    root["unlockedMaps"].push_back(map);

  root["maps"] = Json::object();
  for (const auto &[key, stats] : save.maps) {
    root["maps"][key] = Json{
        {"completed", stats.completed},
        {"deaths", stats.deaths},
        {"playTimeSeconds", stats.playTimeSeconds},
        {"checkpoints", stats.checkpoints},
        {"strawberries", stats.strawberries},
        {"cassette", stats.cassette},
        {"goldenBerry", stats.goldenBerry},
        {"crystalHeart", stats.crystalHeart},
    };
  }

  if (save.currentSession) {
    root["currentSession"] = Json{
        {"mapKey", save.currentSession->mapKey},
        {"level", save.currentSession->level},
        {"inArea", save.currentSession->inArea},
        {"flags", save.currentSession->flags},
    };
  } else {
    root["currentSession"] = nullptr;
  }

  return root.dump(2) + "\n";
}

SaveDecodeStatus decodeSave(std::string_view text, SaveData &save) {
  try {
    const Json root = Json::parse(text.begin(), text.end());
    if (!root.is_object())
      return SaveDecodeStatus::Malformed;

    const auto version = root.find("schemaVersion");
    if (version == root.end() || !version->is_number_integer())
      return SaveDecodeStatus::Malformed;

    const int schema = version->get<int>();
    if (schema > SAVE_SCHEMA_VERSION)
      return SaveDecodeStatus::UnsupportedVersion;

    SaveData parsed;
    bool ok = false;

    if (schema == 1)
      ok = readV1(root, parsed);
    else if (schema == 2)
      ok = readV2(root, parsed);
    else if (schema == 3)
      ok = readV3(root, parsed);
    else if (schema == 4)
      ok = readV4(root, parsed);
    else
      return SaveDecodeStatus::Malformed;

    if (!ok)
      return SaveDecodeStatus::Malformed;

    normalizeSave(parsed);
    save = std::move(parsed);
    return SaveDecodeStatus::Ok;
  } catch (const nlohmann::json::exception &) {
    return SaveDecodeStatus::Malformed;
  }
}

} // namespace celeste::game

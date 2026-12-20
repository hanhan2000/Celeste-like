#include "game/save/save_codec.h"

#include <cmath>
#include <map>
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

bool readMaps(const Json &object, std::map<std::string, MapProgress> &maps) {
  if (!object.contains("maps"))
    return true;
  if (!object.at("maps").is_object())
    return false;

  maps.clear();
  for (const auto &[key, value] : object.at("maps").items()) {
    if (key.empty() || !value.is_object())
      return false;

    MapProgress progress;
    progress.completed = value.value("completed", false);
    progress.deaths = value.value("deaths", 0);
    progress.playTimeSeconds = value.value("playTimeSeconds", 0.0);

    if (progress.deaths < 0 || !std::isfinite(progress.playTimeSeconds) ||
        progress.playTimeSeconds < 0.0)
      return false;

    maps.emplace(key, progress);
  }
  return true;
}

} // namespace

std::string encodeSave(const SaveData &save) {
  Json root;
  root["schemaVersion"] = SAVE_SCHEMA_VERSION;
  root["playerName"] = save.playerName;
  root["currentMap"] = save.currentMap;
  root["currentLevel"] = save.currentLevel;

  root["unlockedMaps"] = Json::array();
  for (const std::string &map : save.unlockedMaps)
    root["unlockedMaps"].push_back(map);

  root["maps"] = Json::object();
  for (const auto &[key, progress] : save.maps) {
    root["maps"][key] = Json{
        {"completed", progress.completed},
        {"deaths", progress.deaths},
        {"playTimeSeconds", progress.playTimeSeconds},
    };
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

    if (version->get<int>() > SAVE_SCHEMA_VERSION)
      return SaveDecodeStatus::UnsupportedVersion;
    if (version->get<int>() != SAVE_SCHEMA_VERSION)
      return SaveDecodeStatus::Malformed; // 以后在这里迁移旧版本

    SaveData parsed;
    if (!readString(root, "playerName", parsed.playerName) ||
        !readString(root, "currentMap", parsed.currentMap) ||
        !readString(root, "currentLevel", parsed.currentLevel) ||
        !readStringSet(root, "unlockedMaps", parsed.unlockedMaps) ||
        !readMaps(root, parsed.maps))
      return SaveDecodeStatus::Malformed;

    if (parsed.currentMap.empty())
      return SaveDecodeStatus::Malformed;

    // 数据不变量：当前地图必须已解锁，并且有进度记录
    parsed.unlockedMaps.insert(parsed.currentMap);
    parsed.maps.try_emplace(parsed.currentMap);

    save = std::move(parsed);
    return SaveDecodeStatus::Ok;
  } catch (const nlohmann::json::exception &) {
    return SaveDecodeStatus::Malformed;
  }
}

} // namespace celeste::game

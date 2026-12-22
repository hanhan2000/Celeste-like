#include "game/map/map_service.h"

#include "engine/asset/asset.h"
#include "engine/service/service_host.h"
#include "game/asset/map_asset.h"

#include <filesystem>

namespace celeste::game {

using namespace celeste::asset;

bool MapService::initialize(service::ServiceHost &host) {
  this->assets = host.get<AssetManager>();
  if (this->assets == nullptr)
    return false;

  return this->catalog.load(*this->assets);
}

std::string MapService::getMapPath(const std::string &mapKey) {
  return "map/" + mapKey + ".bin";
}

const std::vector<ChapterData> &MapService::getChapters() const {
  return this->catalog.getChapters();
}

const ChapterData *MapService::findById(int areaId) const {
  return this->catalog.findById(areaId);
}

const ChapterData *MapService::findByMapKey(const std::string &mapKey) const {
  return this->catalog.findByMapKey(mapKey);
}

int MapService::indexOfMapKey(const std::string &mapKey) const {
  return this->catalog.indexOfMapKey(mapKey);
}

std::string MapService::getAreaName(const std::string &mapKey) const {
  const ChapterData *chapter = this->catalog.findByMapKey(mapKey);
  if (chapter == nullptr)
    return mapKey;

  return chapter->name;
}

std::string MapService::getStartLevel(const std::string &mapKey) const {
  const ChapterData *chapter = this->catalog.findByMapKey(mapKey);
  if (chapter == nullptr)
    return {};

  return chapter->startLevel;
}

std::string MapService::getNextMapKey(const std::string &mapKey) const {
  const int index = this->catalog.indexOfMapKey(mapKey);
  if (index < 0 ||
      index + 1 >= static_cast<int>(this->catalog.getChapters().size()))
    return {};

  return this->catalog.getChapters()
      .at(static_cast<std::size_t>(index + 1))
      .mapKey;
}

bool MapService::isAvailable(const std::string &mapKey) const {
  if (this->assets == nullptr || mapKey.empty())
    return false;

  return std::filesystem::exists(
      this->assets->getPath(MapService::getMapPath(mapKey)));
}

const MapAsset *MapService::loadMap(const std::string &mapKey) {
  if (!this->isAvailable(mapKey))
    return nullptr;

  return this->assets->get<MapAsset>(MapService::getMapPath(mapKey));
}

} // namespace celeste::game

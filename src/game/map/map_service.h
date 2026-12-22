#pragma once

#include "engine/service/service.h"
#include "game/overworld/chapter_catalog.h"

#include <string>
#include <vector>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::game {

class MapAsset;

// 地图目录与资源加载入口。Level 实例仍由场景持有，因为它创建的实体和物理体
// 绑定在场景生命周期上。
class MapService final : public service::Service {
private:
  asset::AssetManager *assets = nullptr;
  ChapterCatalog catalog;

  static std::string getMapPath(const std::string &mapKey);

public:
  bool initialize(service::ServiceHost &host) override;

  const std::vector<ChapterData> &getChapters() const;
  const ChapterData *findById(int areaId) const;
  const ChapterData *findByMapKey(const std::string &mapKey) const;
  int indexOfMapKey(const std::string &mapKey) const;
  std::string getAreaName(const std::string &mapKey) const;
  std::string getStartLevel(const std::string &mapKey) const;
  std::string getNextMapKey(const std::string &mapKey) const;

  bool isAvailable(const std::string &mapKey) const;
  const MapAsset *loadMap(const std::string &mapKey);
};

} // namespace celeste::game

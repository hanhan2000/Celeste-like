#pragma once

#include "engine/asset/asset_importer.h"
#include "engine/rhi/device.h"
#include "engine/service/service.h"

#include <cstdio>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::asset {

class AssetManager;

class Asset : public std::enable_shared_from_this<Asset> {
public:
  virtual ~Asset() = default;
};

class AssetManager : public service::Service {
private:
  const std::string root;
  rhi::RenderDevice *device = nullptr;

  std::unordered_map<std::string, std::shared_ptr<Asset>> assets;
  std::unordered_map<std::string, std::weak_ptr<Asset>> scopedAssets;
  std::unordered_map<std::string, std::shared_ptr<AssetImporter>> importers;
  std::unordered_set<std::string> failed;

  static std::string normalizeExtension(std::string_view extension);
  static std::string getExtension(std::string_view path);

public:
  AssetManager(const std::string &root);
  ~AssetManager() override;

  AssetManager(const AssetManager &) = delete;
  AssetManager &operator=(const AssetManager &) = delete;

  bool initialize(service::ServiceHost &host) override;
  void shutdown() override;

  const std::string &getRoot() const { return this->root; }

  template <typename T>
  void registerImporter(std::shared_ptr<TypedAssetImporter<T>> importer) {
    for (const std::string &extension : importer->getExtensions()) {
      const std::string key =
          std::string(T::TYPE_NAME) + ":" +
          AssetManager::normalizeExtension(extension);
      this->importers.insert_or_assign(key, importer);
    }
  }

  rhi::RenderDevice &getDevice();

private:
  template <typename T>
  std::shared_ptr<Asset> resolve(const std::string &key, bool pin) {
    const std::string fullKey = std::string(T::TYPE_NAME) + ":" + key;
    if (this->failed.contains(fullKey))
      return nullptr;

    const auto pinned = this->assets.find(fullKey);
    if (pinned != this->assets.end())
      return pinned->second;

    const auto scoped = this->scopedAssets.find(fullKey);
    if (scoped != this->scopedAssets.end()) {
      std::shared_ptr<Asset> shared = scoped->second.lock();
      if (shared != nullptr) {
        if (pin) {
          this->assets.emplace(fullKey, shared);
          this->scopedAssets.erase(scoped);
        }
        return shared;
      }
      this->scopedAssets.erase(scoped);
    }

    const std::string importerKey =
        std::string(T::TYPE_NAME) + ":" + AssetManager::getExtension(key);
    const auto importer = this->importers.find(importerKey);
    if (importer == this->importers.end()) {
      std::fprintf(stderr, "没有注册导入器: %s\n", importerKey.c_str());
      return nullptr;
    }

    auto item = std::make_shared<T>();
    if (!importer->second->import(*this, this->getPath(key), *item)) {
      std::fprintf(stderr, "找不到资源: %s\n", fullKey.c_str());
      this->failed.insert(fullKey);
      return nullptr;
    }

    if (pin)
      this->assets.emplace(fullKey, item);
    else
      this->scopedAssets.emplace(fullKey, item);
    return item;
  }

public:
  template <typename T> T *get(const std::string &key) {
    return static_cast<T *>(this->resolve<T>(key, true).get());
  }

  template <typename T> std::shared_ptr<T> acquire(const std::string &key) {
    return std::static_pointer_cast<T>(this->resolve<T>(key, false));
  }

  std::string getPath(std::string_view path) const;
};

} // namespace celeste::asset

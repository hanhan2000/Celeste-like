#pragma once

#include "engine/service/service.h"

#include <cstdio>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>

class AssetManager;

class Asset {
public:
  virtual ~Asset() = default;

  virtual bool load(AssetManager &assetManager, const std::string &path) = 0;
};

class AssetManager : public Service {
private:
  const std::string root;

  std::unordered_map<std::string, std::shared_ptr<Asset>> assets;
  std::unordered_map<std::string, std::weak_ptr<Asset>> scopedAssets;
  std::unordered_set<std::string> failed;

public:
  AssetManager(const std::string &root);
  ~AssetManager() override;

  AssetManager(const AssetManager &) = delete;
  AssetManager &operator=(const AssetManager &) = delete;

  bool initialize(ServiceHost &host) override;
  void shutdown() override;

  const std::string &getRoot() const { return this->root; }

  template <typename T> T *get(const std::string &key) {
    static_assert(std::is_base_of_v<Asset, T>, "T 必须继承 Asset");

    const std::string fullKey = std::string(T::TYPE_NAME) + ":" + key;

    const auto it = this->assets.find(fullKey);
    if (it != this->assets.end())
      return static_cast<T *>(it->second.get());

    const auto scoped = this->scopedAssets.find(fullKey);
    if (scoped != this->scopedAssets.end()) {
      std::shared_ptr<Asset> shared = scoped->second.lock();
      this->scopedAssets.erase(scoped);
      if (shared != nullptr) {
        T *raw = static_cast<T *>(shared.get());
        this->assets.emplace(fullKey, std::move(shared));
        return raw;
      }
    }

    auto item = std::make_shared<T>();
    if (!item->load(*this, this->getPath(key))) {
      std::fprintf(stderr, "找不到资源: %s\n", fullKey.c_str());
      this->failed.insert(fullKey);
      return nullptr;
    }

    T *raw = item.get();
    this->assets.emplace(fullKey, std::move(item));
    return raw;
  }

  template <typename T> std::shared_ptr<T> acquire(const std::string &key) {
    static_assert(std::is_base_of_v<Asset, T>, "T 必须继承 Asset");

    const std::string fullKey = std::string(T::TYPE_NAME) + ":" + key;

    const auto pinned = this->assets.find(fullKey);
    if (pinned != this->assets.end())
      return std::static_pointer_cast<T>(pinned->second);

    const auto scoped = this->scopedAssets.find(fullKey);
    if (scoped != this->scopedAssets.end()) {
      std::shared_ptr<Asset> shared = scoped->second.lock();
      if (shared != nullptr)
        return std::static_pointer_cast<T>(shared);
      this->scopedAssets.erase(scoped);
    }

    auto item = std::make_shared<T>();
    if (!item->load(*this, this->getPath(key))) {
      std::fprintf(stderr, "找不到资源: %s\n", fullKey.c_str());
      this->failed.insert(fullKey);
      return nullptr;
    }

    this->scopedAssets.emplace(fullKey, item);
    return item;
  }

  std::string getPath(std::string_view path) const;
};

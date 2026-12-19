#pragma once

#include "engine/service/service.h"

#include <cstdio>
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

  std::unordered_map<std::string, Asset *> assets;
  std::unordered_set<std::string> failed;

public:
  AssetManager(const std::string &root);
  ~AssetManager() override;

  AssetManager(const AssetManager &) = delete;
  AssetManager &operator=(const AssetManager &) = delete;

  bool initialize(ServiceHost &host) override;
  void shutdown() override;

  template <typename T> T *get(const std::string key) {
    static_assert(std::is_base_of_v<Asset, T>, "T 必须继承 Asset");

    const std::string fullKey = std::string(T::TYPE_NAME) + ":" + key;

    const auto it = this->assets.find(fullKey);
    if (it != this->assets.end())
      return static_cast<T *>(it->second);

    T *item = new T();
    if (!item->load(*this, this->getPath(key))) {
      std::fprintf(stderr, "找不到资源: %s\n", fullKey.c_str());
      this->failed.insert(fullKey);
      delete item;
      return nullptr;
    }

    this->assets.emplace(fullKey, item);
    return item;
  }

  std::string getPath(std::string_view path) const;
};

#pragma once

#include "engine/asset/asset.h"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

namespace celeste::asset {

class AssetScope {
private:
  AssetManager &manager;
  std::unordered_map<std::string, std::shared_ptr<Asset>> owned;

public:
  explicit AssetScope(AssetManager &manager) : manager(manager) {}

  AssetScope(const AssetScope &) = delete;
  AssetScope &operator=(const AssetScope &) = delete;

  AssetManager &getManager() const { return this->manager; }

  template <typename T> T *load(std::string_view key) {
    const std::string fullKey =
        std::string(T::TYPE_NAME) + ":" + std::string(key);
    const auto existing = this->owned.find(fullKey);
    if (existing != this->owned.end())
      return static_cast<T *>(existing->second.get());

    std::shared_ptr<T> asset = this->manager.acquire<T>(std::string(key));
    if (asset == nullptr)
      return nullptr;

    T *raw = asset.get();
    this->owned.emplace(fullKey, std::move(asset));
    return raw;
  }
};

} // namespace celeste::asset

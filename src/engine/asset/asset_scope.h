#pragma once

#include "engine/asset/asset.h"

#include <memory>
#include <string_view>
#include <vector>

class AssetScope {
private:
  AssetManager &manager;
  std::vector<std::shared_ptr<Asset>> owned;

public:
  explicit AssetScope(AssetManager &manager) : manager(manager) {}

  AssetScope(const AssetScope &) = delete;
  AssetScope &operator=(const AssetScope &) = delete;

  AssetManager &getManager() const { return this->manager; }

  template <typename T> T *load(std::string_view key) {
    std::shared_ptr<T> asset = this->manager.acquire<T>(std::string(key));
    if (asset == nullptr)
      return nullptr;

    T *raw = asset.get();
    this->owned.emplace_back(std::move(asset));
    return raw;
  }
};

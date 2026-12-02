#include "asset.h"
#include <cstdio>
#include <string>
#include <type_traits>

AssetManager::AssetManager(const std::string &root)
    : root(root.ends_with("/") ? root.substr(0, root.size() - 1) : root) {}

template <typename T> T *AssetManager::get(const std::string key) {
  static_assert(std::is_base_of_v<Asset, T>, "T 必须继承 Asset");

  const std::string fullKey = std::string(T::TYPE_NAME) + ":" + key;

  const auto it = this->assets.find(fullKey);
  if (it != this->assets.end())
    return static_cast<T *>(it->second);

  T *item = new T();
  if (!item->load(this->getPath(key))) {
    std::fprintf(stderr, "找不到资源: %s\n", fullKey.c_str());
    this->failed.insert(fullKey);
    delete item;
    return nullptr;
  }

  this->assets.emplace(fullKey, item);
  return item;
}

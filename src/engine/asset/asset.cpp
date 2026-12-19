#include "asset.h"

#include "engine/service/service_host.h"
#include "engine/window/window.h"

#include <string>

AssetManager::AssetManager(const std::string &root)
    : root(root.ends_with("/") ? root.substr(0, root.size() - 1) : root) {}

AssetManager::~AssetManager() { this->shutdown(); }

bool AssetManager::initialize(ServiceHost &host) {
  return host.require<Window>() != nullptr;
}

void AssetManager::shutdown() {
  for (auto &entry : this->assets)
    delete entry.second;

  this->assets.clear();
  this->failed.clear();
}

std::string AssetManager::getPath(std::string_view path) const {
  if (path.size() == 0)
    return this->root;

  if (path.front() == '/')
    path.remove_prefix(1);

  std::string result;
  result.reserve(root.size() + 1 + path.size());

  result.append(root);
  result.push_back('/');
  result.append(path);

  return result;
}

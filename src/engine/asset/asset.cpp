#include "asset.h"

#include "engine/render/render_service.h"
#include "engine/service/service_host.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

namespace celeste::asset {

using namespace celeste::render;
using namespace celeste::service;

AssetManager::AssetManager(const std::string &root)
    : root(root.ends_with("/") ? root.substr(0, root.size() - 1) : root) {}

AssetManager::~AssetManager() { this->shutdown(); }

bool AssetManager::initialize(ServiceHost &host) {
  RenderService *render = host.require<RenderService>();
  if (render == nullptr)
    return false;

  this->device = &render->getDevice();
  return true;
}

void AssetManager::shutdown() {
  this->assets.clear();
  this->scopedAssets.clear();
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

std::string AssetManager::normalizeExtension(std::string_view extension) {
  if (!extension.empty() && extension.front() == '.')
    extension.remove_prefix(1);

  std::string result(extension);
  std::transform(result.begin(), result.end(), result.begin(),
                 [](unsigned char c) {
                   return static_cast<char>(std::tolower(c));
                 });
  return result;
}

std::string AssetManager::getExtension(std::string_view path) {
  return AssetManager::normalizeExtension(
      std::filesystem::path(path).extension().string());
}

rhi::RenderDevice &AssetManager::getDevice() { return *this->device; }

} // namespace celeste::asset

#pragma once

#include <string>
#include <vector>

namespace celeste::asset {

class Asset;
class AssetManager;

class AssetImporter {
public:
  virtual ~AssetImporter() = default;

  virtual std::vector<std::string> getExtensions() const = 0;
  virtual bool import(AssetManager &assetManager, const std::string &path,
                      Asset &asset) const = 0;
};

template <typename T>
class TypedAssetImporter : public AssetImporter {
public:
  bool import(AssetManager &assetManager, const std::string &path,
              Asset &asset) const final {
    return this->import(assetManager, path, static_cast<T &>(asset));
  }

protected:
  virtual bool import(AssetManager &assetManager, const std::string &path,
                      T &asset) const = 0;
};

} // namespace celeste::asset

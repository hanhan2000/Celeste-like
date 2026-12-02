#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

class Asset {
public:
  virtual ~Asset() = default;

  virtual bool load(std::string path);
};

class AssetManager {
private:
  const std::string root;

  std::unordered_map<std::string, Asset *> assets;
  std::unordered_set<std::string> failed;

public:
  AssetManager(const std::string &root);
  ~AssetManager() = default;

  AssetManager(const AssetManager &) = delete;
  AssetManager &operator=(const AssetManager &) = delete;

  template <typename T> T *get(const std::string key);

  std::string getPath(std::string_view path) const {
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
};

#pragma once

#include "engine/entity/entity.h"

#include <memory>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace celeste::entity {

class EntityTracker {
private:
  struct BucketBase {
    virtual ~BucketBase() = default;
  };

  template <typename T> struct Bucket final : BucketBase {
    std::vector<T *> entities;
  };

  std::unordered_map<std::type_index, std::unique_ptr<BucketBase>> buckets;

public:
  template <typename T> void track(T &entity) {
    static_assert(std::is_base_of_v<Entity, T>);

    const std::type_index key(typeid(T));
    auto it = this->buckets.find(key);
    if (it == this->buckets.end()) {
      auto bucket = std::make_unique<Bucket<T>>();
      it = this->buckets.emplace(key, std::move(bucket)).first;
    }

    static_cast<Bucket<T> *>(it->second.get())->entities.push_back(&entity);
  }

  template <typename T> T *getEntity() const {
    const auto it = this->buckets.find(std::type_index(typeid(T)));
    if (it == this->buckets.end())
      return nullptr;

    const auto &entities =
        static_cast<const Bucket<T> *>(it->second.get())->entities;
    if (entities.empty())
      return nullptr;

    return entities.front();
  }

  template <typename T> const std::vector<T *> &getEntities() const {
    static const std::vector<T *> EMPTY;
    const auto it = this->buckets.find(std::type_index(typeid(T)));
    if (it == this->buckets.end())
      return EMPTY;

    return static_cast<const Bucket<T> *>(it->second.get())->entities;
  }

  void clear() { this->buckets.clear(); }
};

}

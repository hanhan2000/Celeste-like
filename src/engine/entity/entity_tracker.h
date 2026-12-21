#pragma once

#include "engine/entity/entity.h"

#include <type_traits>
#include <vector>

namespace celeste::entity {

class EntityTracker {
private:
  std::vector<Entity *> entries;

public:
  template <typename T> void track(T &entity) {
    static_assert(std::is_base_of_v<Entity, T>);
    this->entries.push_back(&entity);
  }

  void untrack(const Entity &entity) {
    for (auto it = this->entries.begin(); it != this->entries.end(); ++it) {
      if (*it != &entity)
        continue;

      this->entries.erase(it);
      return;
    }
  }

  template <typename T> T *getEntity() const {
    for (Entity *entity : this->entries) {
      if (auto *typed = dynamic_cast<T *>(entity))
        return typed;
    }

    return nullptr;
  }

  template <typename T> std::vector<T *> getEntities() const {
    std::vector<T *> result;

    for (Entity *entity : this->entries) {
      if (auto *typed = dynamic_cast<T *>(entity))
        result.push_back(typed);
    }

    return result;
  }

  void clear() { this->entries.clear(); }
};

} // namespace celeste::entity

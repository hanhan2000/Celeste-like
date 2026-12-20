#pragma once

#include "engine/service/service.h"

#include <cassert>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <typeindex>
#include <utility>
#include <vector>

namespace celeste::service {

class ServiceHost {
private:
  enum class State {
    Registered,
    Initializing,
    Initialized,
  };

  struct Entry {
    std::type_index type;
    std::unique_ptr<Service> service;
    State state = State::Registered;
  };

  std::vector<Entry> entries;
  std::vector<std::size_t> initializationOrder;

  ServiceHost *parent = nullptr;

  bool initialized = false;
  bool initializing = false;
  bool dependencyFailed = false;

  std::size_t find(std::type_index type) const;
  bool initializeEntry(std::size_t index);

public:
  ServiceHost() = default;
  ~ServiceHost();

  ServiceHost(const ServiceHost &) = delete;
  ServiceHost &operator=(const ServiceHost &) = delete;

  void setParent(ServiceHost *parent) { this->parent = parent; }

  template <typename T, typename... Args> T &add(Args &&...args) {
    static_assert(std::is_base_of_v<Service, T>);
    assert(!this->initialized && !this->initializing);

    const std::type_index type(typeid(T));
    const auto index = this->find(type);

    if (index < this->entries.size())
      return static_cast<T &>(*this->entries[index].service);

    auto service = std::make_unique<T>(std::forward<Args>(args)...);
    T *raw = service.get();

    this->entries.push_back({type, std::move(service), State::Registered});
    return *raw;
  }

  template <typename T> T *get() {
    const auto index = this->find(std::type_index(typeid(T)));
    if (index >= this->entries.size())
      return this->parent != nullptr ? this->parent->get<T>() : nullptr;

    return static_cast<T *>(this->entries[index].service.get());
  }

  template <typename T> const T *get() const {
    const auto index = this->find(std::type_index(typeid(T)));
    if (index >= this->entries.size())
      return this->parent != nullptr ? this->parent->get<T>() : nullptr;

    return static_cast<const T *>(this->entries[index].service.get());
  }

  template <typename T> T *require() {
    const auto index = this->find(std::type_index(typeid(T)));

    if (index < this->entries.size()) {
      if (!this->initializeEntry(index)) {
        this->dependencyFailed = true;
        return nullptr;
      }

      return static_cast<T *>(this->entries[index].service.get());
    }

    if (this->parent == nullptr) {
      this->dependencyFailed = true;
      return nullptr;
    }

    T *service = this->parent->require<T>();
    if (service == nullptr)
      this->dependencyFailed = true;

    return service;
  }

  bool initialize();

  void shutdown();
};

} // namespace celeste::service

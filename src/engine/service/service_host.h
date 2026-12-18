#pragma once

#include "engine/service/service.h"

#include <memory>
#include <type_traits>
#include <typeindex>
#include <utility>
#include <vector>

class ServiceHost {
private:
  struct Entry {
    std::type_index type;
    std::unique_ptr<Service> service;
    bool initialized = false;
  };

  std::vector<Entry> entries;
  bool initialized = false;

public:
  ServiceHost() = default;
  ~ServiceHost();

  ServiceHost(const ServiceHost &) = delete;
  ServiceHost &operator=(const ServiceHost &) = delete;

  template <typename T, typename... Args> T &add(Args &&...args) {
    static_assert(std::is_base_of_v<Service, T>);

    const std::type_index type(typeid(T));
    for (const auto &entry : this->entries)
      if (entry.type == type)
        return static_cast<T &>(*entry.service);

    auto service = std::make_unique<T>(std::forward<Args>(args)...);
    T *raw = service.get();
    this->entries.push_back({type, std::move(service), false});
    return *raw;
  }

  template <typename T> T *get() {
    const std::type_index type(typeid(T));
    for (auto &entry : this->entries)
      if (entry.type == type)
        return static_cast<T *>(entry.service.get());

    return nullptr;
  }

  template <typename T> const T *get() const {
    const std::type_index type(typeid(T));
    for (const auto &entry : this->entries)
      if (entry.type == type)
        return static_cast<const T *>(entry.service.get());

    return nullptr;
  }

  bool initialize();
  void shutdown();
};

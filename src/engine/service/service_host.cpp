#include "engine/service/service_host.h"

namespace celeste::service {

ServiceHost::~ServiceHost() { this->shutdown(); }

std::size_t ServiceHost::find(std::type_index type) const {
  for (std::size_t i = 0; i < this->entries.size(); ++i) {
    if (this->entries[i].type == type)
      return i;
  }

  return this->entries.size();
}

bool ServiceHost::initializeEntry(std::size_t index) {
  Entry &entry = this->entries[index];

  if (entry.state == State::Initialized)
    return true;

  if (entry.state == State::Initializing)
    return false;

  entry.state = State::Initializing;

  const bool ok = entry.service->initialize(*this);

  if (!ok || this->dependencyFailed) {
    entry.service->shutdown();
    entry.state = State::Registered;
    return false;
  }

  entry.state = State::Initialized;
  this->initializationOrder.push_back(index);

  return true;
}

bool ServiceHost::initialize() {
  if (this->initialized)
    return true;

  this->dependencyFailed = false;
  this->initializing = true;

  for (std::size_t i = 0; i < this->entries.size(); ++i) {
    if (!this->initializeEntry(i)) {
      this->shutdown();
      return false;
    }
  }

  this->initializing = false;
  this->initialized = true;

  return true;
}

void ServiceHost::shutdown() {
  for (auto it = this->initializationOrder.rbegin();
       it != this->initializationOrder.rend(); ++it) {
    Entry &entry = this->entries[*it];
    entry.service->shutdown();
    entry.state = State::Registered;
  }

  this->initializationOrder.clear();
  this->initialized = false;
  this->initializing = false;
}

} // namespace celeste::service

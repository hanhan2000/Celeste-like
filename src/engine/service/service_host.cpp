#include "engine/service/service_host.h"

ServiceHost::~ServiceHost() { this->shutdown(); }

bool ServiceHost::initialize() {
  if (this->initialized)
    return true;

  this->initialized = true;

  for (auto &entry : this->entries) {
    if (!entry.service->initialize(*this)) {
      this->shutdown();
      return false;
    }

    entry.initialized = true;
  }

  return true;
}

void ServiceHost::shutdown() {
  if (!this->initialized)
    return;

  for (auto it = this->entries.rbegin(); it != this->entries.rend(); ++it) {
    if (!it->initialized)
      continue;

    it->service->shutdown();
    it->initialized = false;
  }

  this->initialized = false;
}

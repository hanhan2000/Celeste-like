#pragma once

#include "engine/event/event.h"

#include <string>

namespace celeste::game {

class SetSessionFlagRequestedEvent final : public event::Event {
private:
  std::string flag;

public:
  explicit SetSessionFlagRequestedEvent(const std::string &flag)
      : flag(flag) {}

  const std::string &getFlag() const { return this->flag; }
};

} // namespace celeste::game

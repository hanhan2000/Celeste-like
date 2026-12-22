#pragma once

#include "engine/event/event.h"

namespace celeste::game {

class Bridge;

class BridgeCollapseEvent final : public event::Event {
private:
  const Bridge *source = nullptr;

public:
  explicit BridgeCollapseEvent(const Bridge &source) : source(&source) {}

  const Bridge *getSource() const { return this->source; }
};

} // namespace celeste::game

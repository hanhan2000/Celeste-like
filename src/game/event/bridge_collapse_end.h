#pragma once

#include "engine/event/event.h"

namespace celeste::game {

class Bridge;

class BridgeCollapseEndEvent final : public event::Event {
private:
  const Bridge *source = nullptr;

public:
  explicit BridgeCollapseEndEvent(const Bridge &source) : source(&source) {}

  const Bridge *getSource() const { return this->source; }
};

} // namespace celeste::game

#pragma once

#include "engine/event/event.h"

namespace celeste::game {

enum class GrannyLaughType { FirstPhrase, OneHa };

class GrannyLaughEvent : public event::Event {
private:
  GrannyLaughType type;

public:
  explicit GrannyLaughEvent(GrannyLaughType type) : type(type) {}

  GrannyLaughType getType() const { return this->type; }
};

} // namespace celeste::game

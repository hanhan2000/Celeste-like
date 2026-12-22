#pragma once

#include "engine/script/task.h"

namespace celeste::script {

class Script {
public:
  virtual ~Script() = default;

  Script(const Script &) = delete;
  Script &operator=(const Script &) = delete;

  virtual Task run() = 0;
  virtual void onEnd(bool skipped) { (void)skipped; }

protected:
  Script() = default;
};

} // namespace celeste::script

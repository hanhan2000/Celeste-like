#pragma once

#include "engine/script/task.h"

namespace celeste::cutscene {

class Cutscene {
public:
  virtual ~Cutscene() = default;

  Cutscene(const Cutscene &) = delete;
  Cutscene &operator=(const Cutscene &) = delete;

  virtual script::Task run() = 0;

  virtual void onEnd(bool skipped) { (void)skipped; }

protected:
  Cutscene() = default;
};

} // namespace celeste::cutscene

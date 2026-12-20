#pragma once

#include "engine/script/task.h"

namespace celeste::cutscene {

class Cutscene {
public:
  virtual ~Cutscene() = default;

  Cutscene(const Cutscene &) = delete;
  Cutscene &operator=(const Cutscene &) = delete;

  // 过场剧本；返回即演出结束
  virtual script::Task run() = 0;

  // 正常结束与跳过都会调用；此时脚本协程已经销毁
  virtual void onEnd(bool skipped) { (void)skipped; }

protected:
  Cutscene() = default;
};

} // namespace celeste::cutscene

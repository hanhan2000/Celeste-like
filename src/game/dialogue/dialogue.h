#pragma once

#include "engine/script/task.h"
#include "engine/service/service.h"
#include "game/asset/dialogue_asset.h"

#include <functional>
#include <string>

namespace celeste::scene {
class Scene;
}

namespace celeste::game {

class DialogueLayer;
using DialogueTriggerHandler =
    std::function<script::Task(const std::string &)>;

class Dialogue : public service::Service {
private:
  scene::Scene &scene;
  DialogueLayer *active = nullptr;

  DialogueLayer *open(DialogueScript script, DialogueTriggerHandler onTrigger);

public:
  explicit Dialogue(scene::Scene &scene);
  ~Dialogue() override = default;

  Dialogue(const Dialogue &) = delete;
  Dialogue &operator=(const Dialogue &) = delete;

  script::Task say(const std::string &catalogPath, const std::string &key,
                   DialogueTriggerHandler onTrigger = {});
  void close();
};

} // namespace celeste::game

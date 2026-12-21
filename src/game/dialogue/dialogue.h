#pragma once

#include "engine/script/task.h"
#include "engine/service/service.h"
#include "game/asset/dialogue_asset.h"

#include <string>
#include <vector>

namespace celeste::scene {
class Scene;
}

namespace celeste::game {

class DialogueLayer;

class Dialogue : public service::Service {
private:
  scene::Scene &scene;
  std::string catalogPath;
  DialogueLayer *active = nullptr;

  DialogueLayer *open(std::vector<DialogueLine> entries);

public:
  Dialogue(scene::Scene &scene, std::string catalogPath);
  ~Dialogue() override = default;

  Dialogue(const Dialogue &) = delete;
  Dialogue &operator=(const Dialogue &) = delete;

  script::Task say(const std::string &key);
  void close();
};

} // namespace celeste::game

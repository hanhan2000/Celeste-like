#include "game/dialogue/dialogue.h"

#include "engine/asset/asset_scope.h"
#include "engine/scene/scene.h"
#include "engine/scene/scene_layer_stack.h"
#include "game/asset/dialogue_asset.h"
#include "game/dialogue/dialogue_layer.h"

#include <cstdio>
#include <memory>
#include <utility>

namespace celeste::game {

Dialogue::Dialogue(scene::Scene &scene, std::string catalogPath)
    : scene(scene), catalogPath(std::move(catalogPath)) {}

DialogueLayer *Dialogue::open(DialogueScript script,
                              DialogueTriggerHandler onTrigger) {
  if (this->active != nullptr)
    return nullptr;

  DialogueLayer *created = nullptr;
  const bool pushed = this->scene.getLayers().push(
      [&created, script = std::move(script),
       onTrigger = std::move(onTrigger)]() mutable {
        auto layer = std::make_unique<DialogueLayer>(std::move(script),
                                                     std::move(onTrigger));
        created = layer.get();
        return layer;
      });
  if (!pushed)
    return nullptr;

  this->active = created;
  return created;
}

void Dialogue::close() {
  if (this->active == nullptr)
    return;

  DialogueLayer *layer = this->active;
  this->active = nullptr;
  if (this->scene.getLayers().pop())
    return;

  this->active = layer;
}

script::Task Dialogue::say(const std::string &key,
                           DialogueTriggerHandler onTrigger) {
  if (this->active != nullptr)
    co_return;

  DialogueAsset *asset =
      this->scene.getAssets().load<DialogueAsset>(this->catalogPath);
  if (asset == nullptr)
    co_return;

  const DialogueScript *script = asset->get(key);
  if (script == nullptr || script->entries.empty()) {
    std::fprintf(stderr, "找不到对白: %s\n", key.c_str());
    co_return;
  }

  if (this->open(*script, std::move(onTrigger)) == nullptr) {
    std::fprintf(stderr, "打开对白失败: %s\n", key.c_str());
    co_return;
  }

  struct CloseGuard {
    Dialogue &dialogue;
    ~CloseGuard() { this->dialogue.close(); }
  } guard{*this};

  co_await script::waitUntil([this] {
    return this->active == nullptr || this->active->isDone();
  });
}

} // namespace celeste::game

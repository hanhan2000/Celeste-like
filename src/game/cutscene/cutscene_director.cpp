#include "game/cutscene/cutscene_director.h"

#include "engine/core/time.h"
#include "game/cutscene/cs00_ending.h"
#include "game/cutscene/cs00_granny.h"
#include "game/cutscene/cutscene_runner.h"
#include "game/dialogue/dialogue.h"
#include "game/entity/bird_npc.h"
#include "game/entity/bridge/bridge.h"
#include "game/entity/npc00_granny.h"
#include "game/event/bird_ending_requested.h"
#include "game/event/granny_talk_requested.h"
#include "game/render/camera_zoom.h"
#include "game/scene/scene.h"

namespace celeste::game {

CutsceneDirector::CutsceneDirector(GameScene &scene, Dialogue &dialogue,
                                   CameraZoom &camera, core::Time &time,
                                   input::InputRouter &input,
                                   event::EventManager &events)
    : scene(scene), dialogue(dialogue), camera(camera), time(time),
      runner(std::make_unique<CutsceneRunner>(input)) {
  this->subscriptions.push_back(events.subscribe<GrannyTalkRequestedEvent>(
      [this](const GrannyTalkRequestedEvent &event) {
        this->onGrannyTalkRequested(event);
      }));

  this->subscriptions.push_back(events.subscribe<BirdEndingRequestedEvent>(
      [this](const BirdEndingRequestedEvent &event) {
        this->onBirdEndingRequested(event);
      }));
}

CutsceneDirector::~CutsceneDirector() {
  this->subscriptions.clear();
  this->runner.reset();
}

void CutsceneDirector::onGrannyTalkRequested(
    const GrannyTalkRequestedEvent &event) {
  if (!this->runner->play(std::make_unique<Cs00Granny>(
          event.getPlayer(), event.getGranny(), this->dialogue, this->camera)))
    return;

  event.getGranny().beginTalking();
}

void CutsceneDirector::onBirdEndingRequested(
    const BirdEndingRequestedEvent &event) {
  Bridge *bridge = this->scene.findFirst<Bridge>();
  if (!this->runner->play(std::make_unique<Cs00Ending>(
          event.getPlayer(), event.getBird(), bridge, this->time, this->scene)))
    return;

  event.getBird().markTriggered();
}

void CutsceneDirector::update(float dt) { this->runner->update(dt); }

void CutsceneDirector::skip() { this->runner->skip(); }

bool CutsceneDirector::isPlaying() const { return this->runner->isPlaying(); }

} // namespace celeste::game

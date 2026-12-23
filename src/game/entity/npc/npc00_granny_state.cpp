#include "game/entity/npc/npc00_granny_state.h"

namespace celeste::game {

using namespace celeste::entity;

void NPC00GrannyIdleState::enter(NPC00Granny &granny) {
  granny.startAnimation(GrannyPose::Idle, granny.idleAnimation);
}

std::unique_ptr<EntityState<NPC00Granny>>
NPC00GrannyIdleState::update(NPC00Granny &granny, float dt) {
  granny.updateAnimation(dt);
  return nullptr;
}

void NPC00GrannyLaughState::enter(NPC00Granny &granny) {
  granny.startAnimation(GrannyPose::Laugh, granny.laughAnimation);
}

std::unique_ptr<EntityState<NPC00Granny>>
NPC00GrannyLaughState::update(NPC00Granny &granny, float dt) {
  granny.updateAnimation(dt);
  return nullptr;
}

void NPC00GrannyAirQuotesState::enter(NPC00Granny &granny) {
  granny.startAnimation(GrannyPose::AirQuotes, granny.airQuotesAnimation);
}

std::unique_ptr<EntityState<NPC00Granny>>
NPC00GrannyAirQuotesState::update(NPC00Granny &granny, float dt) {
  if (granny.updateAnimation(dt))
    return std::make_unique<NPC00GrannyPointCaneState>();

  return nullptr;
}

void NPC00GrannyPointCaneState::enter(NPC00Granny &granny) {
  granny.startAnimation(GrannyPose::PointCane, granny.pointCaneAnimation);
}

std::unique_ptr<EntityState<NPC00Granny>>
NPC00GrannyPointCaneState::update(NPC00Granny &granny, float dt) {
  granny.updateAnimation(dt);
  return nullptr;
}

} // namespace celeste::game

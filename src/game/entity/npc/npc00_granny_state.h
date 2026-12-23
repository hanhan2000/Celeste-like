#pragma once

#include "engine/entity/state.h"
#include "game/entity/npc/npc00_granny.h"

#include <memory>

namespace celeste::game {

class NPC00GrannyIdleState : public entity::EntityState<NPC00Granny> {
public:
  void enter(NPC00Granny &granny) override;

  std::unique_ptr<entity::EntityState<NPC00Granny>> update(
      NPC00Granny &granny, float dt) override;
};

class NPC00GrannyLaughState : public entity::EntityState<NPC00Granny> {
public:
  void enter(NPC00Granny &granny) override;

  std::unique_ptr<entity::EntityState<NPC00Granny>> update(
      NPC00Granny &granny, float dt) override;
};

class NPC00GrannyAirQuotesState : public entity::EntityState<NPC00Granny> {
public:
  void enter(NPC00Granny &granny) override;

  std::unique_ptr<entity::EntityState<NPC00Granny>> update(
      NPC00Granny &granny, float dt) override;
};

class NPC00GrannyPointCaneState : public entity::EntityState<NPC00Granny> {
public:
  void enter(NPC00Granny &granny) override;

  std::unique_ptr<entity::EntityState<NPC00Granny>> update(
      NPC00Granny &granny, float dt) override;
};

} // namespace celeste::game

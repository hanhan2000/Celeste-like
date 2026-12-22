#include "engine/animation/animation_machine.h"

#include <utility>

namespace celeste::animation {

void AnimationStateMachine::addState(AnimationState state) {
  this->states.insert_or_assign(state.name, std::move(state));
}

void AnimationStateMachine::addTransition(AnimationTransition transition) {
  this->transitions.push_back(std::move(transition));
}

void AnimationStateMachine::setInitialState(const std::string &name) {
  this->playState(name);
}

void AnimationStateMachine::playState(const std::string &name) {
  const auto it = this->states.find(name);

  if (it == this->states.end())
    return;

  this->currentState = name;
  this->player.play(it->second.animation, it->second.speed);
}

void AnimationStateMachine::setBool(const std::string &name, bool value) {
  this->parameters.setBool(name, value);
}

void AnimationStateMachine::setFloat(const std::string &name, float value) {
  this->parameters.setFloat(name, value);
}

void AnimationStateMachine::setTrigger(const std::string &name) {
  this->parameters.setTrigger(name);
}

bool AnimationStateMachine::matches(
    const AnimationTransition &transition) const {
  for (const AnimationCondition &condition : transition.conditions) {
    switch (condition.op) {
    case AnimationConditionOp::BOOL_TRUE:
      if (!this->parameters.getBool(condition.parameter))
        return false;
      break;

    case AnimationConditionOp::BOOL_FALSE:
      if (this->parameters.getBool(condition.parameter))
        return false;
      break;

    case AnimationConditionOp::GREATER:
      if (!(this->parameters.getFloat(condition.parameter) > condition.value))
        return false;
      break;

    case AnimationConditionOp::LESS:
      if (!(this->parameters.getFloat(condition.parameter) < condition.value))
        return false;
      break;

    case AnimationConditionOp::TRIGGER:
      if (!this->parameters.getTrigger(condition.parameter))
        return false;
      break;
    }
  }

  return true;
}

void AnimationStateMachine::update(float dt) {
  if (this->currentState.empty())
    return;

  for (const AnimationTransition &transition : this->transitions) {
    if (!transition.from.empty() && transition.from != this->currentState)
      continue;

    if (!this->matches(transition))
      continue;

    const auto target = this->states.find(transition.to);
    if (target == this->states.end())
      continue;

    for (const AnimationCondition &condition : transition.conditions)
      if (condition.op == AnimationConditionOp::TRIGGER)
        this->parameters.consumeTrigger(condition.parameter);

    this->currentState = transition.to;
    this->player.play(target->second.animation, target->second.speed);
    break;
  }

  this->player.update(dt);
}

const Frame *AnimationStateMachine::getCurrentFrame() const {
  return this->player.getCurrentFrame();
}

const std::string &AnimationStateMachine::getCurrentState() const {
  return this->currentState;
}

} // namespace celeste::animation

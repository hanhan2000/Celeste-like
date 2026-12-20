#pragma once

#include <string>
#include <unordered_map>
#include <unordered_set>

namespace celeste::animation {

class AnimationParameters {
private:
  std::unordered_map<std::string, bool> bools;
  std::unordered_map<std::string, float> floats;
  std::unordered_set<std::string> triggers;

public:
  bool getBool(const std::string &name) const;
  void setBool(const std::string &name, bool value);

  float getFloat(const std::string &name) const;
  void setFloat(const std::string &name, float value);

  bool getTrigger(const std::string &name) const;
  void setTrigger(const std::string &name);
  bool consumeTrigger(const std::string &name);
};

} // namespace celeste::animation

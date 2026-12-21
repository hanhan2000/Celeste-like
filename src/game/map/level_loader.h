#pragma once

namespace celeste::game {

class Level;

class LevelLoader {
public:
  static void spawn(Level &level);
};

} // namespace celeste::game

#pragma once

namespace celeste::scene {
class Scene;
}

namespace celeste::game {

void playSfx(scene::Scene &scene, const char *path, float volume = 1.0f);

} // namespace celeste::game

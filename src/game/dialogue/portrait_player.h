#pragma once

#include "game/asset/portrait_asset.h"

#include <random>
#include <string>

namespace celeste::game {

class PortraitPlayer {
private:
  const PortraitSpriteData *sprite = nullptr;
  const PortraitAnimation *animation = nullptr;
  std::string animationId;
  int frameIndex = 0;
  float timer = 0.0f;
  bool finished = false;
  std::mt19937 random{0x5EED1234u};

  const PortraitLink *chooseNext();

public:
  void setSprite(const PortraitSpriteData *value);
  void clear();

  bool play(const std::string &id, bool restart = false);
  void update(float dt);

  const PortraitSpriteData *getSprite() const { return this->sprite; }
  const PortraitFrame *getFrame() const;
  bool isFinished() const { return this->finished; }
};

} // namespace celeste::game

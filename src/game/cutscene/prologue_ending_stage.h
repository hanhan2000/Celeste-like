#pragma once

#include "engine/math/vec.h"

#include <memory>

namespace celeste::effect {
class ScreenEffects;
}

namespace celeste::game {

class BirdNPC;
class BirdTutorialLayer;
class GameScene;
class HiresSnow;
class PrologueEndingLayer;
class TitleOverlay;

class PrologueEndingStage {
private:
  static constexpr float ENDING_EASE_SPEED = 1.0f / 4.0f;
  static constexpr float ENDING_SNOW_FADE_SPEED = 0.5f;
  static constexpr float ENDING_EFFECT_FADE_SPEED = 0.5f;
  static constexpr float ENDING_CAMERA_RISE = 3900.0f;
  static constexpr float BIRD_TUTORIAL_ANCHOR_OFFSET_Y = -16.0f;
  static constexpr float UI_SCREEN_WIDTH = 1920.0f;

  GameScene &scene;

  BirdTutorialLayer *tutorial = nullptr;
  bool tutorialOpen = false;

  PrologueEndingLayer *endingLayer = nullptr;
  bool endingLayerOpen = false;
  std::unique_ptr<effect::ScreenEffects> endingEffects;
  HiresSnow *endingSnow = nullptr;
  TitleOverlay *endingOverlay = nullptr;

  math::Vec2 cameraStart;
  float levelTop = 0.0f;
  float ease = 0.0f;
  float snowAlpha = 1.0f;
  float effectAlpha = 0.0f;

public:
  explicit PrologueEndingStage(GameScene &scene);
  ~PrologueEndingStage();

  bool showTutorial(const BirdNPC &bird);
  bool isTutorialConfirmed() const;
  void closeTutorial();
  void detachTutorial();

  void startEnding();
  bool advanceEnding(float delta);
  void finishEnding();
  void updateEndingEffects(float delta);
  void stop();
};

} // namespace celeste::game

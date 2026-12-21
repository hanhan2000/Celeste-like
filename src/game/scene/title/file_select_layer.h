#pragma once

#include "engine/animation/wiggler.h"
#include "engine/scene/scene_layer.h"

#include <array>
#include <functional>
#include <string>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class BitmapFont;
class Subtexture;
class Texture;
} // namespace celeste::render

namespace celeste::scene {
class SceneLayerContext;
} // namespace celeste::scene

namespace celeste::game {

class TextureAtlas;

struct FileSelectSlot {
  enum class Status {
    Empty,
    Ready,
    Corrupted,
  };

  Status status = Status::Empty;
  std::string playerName;
  std::string areaName;
  int deaths = 0;
  double playTimeSeconds = 0.0;
};

class FileSelectLayer : public scene::SceneLayer {
public:
  static constexpr int SLOT_COUNT = 3;

  using SlotLoader = std::function<FileSelectSlot(int)>;
  using StartHandler = std::function<void(int, bool)>;
  using DeleteHandler = std::function<bool(int)>;
  using CancelHandler = std::function<void()>;
  using SoundHandler = std::function<void(const char *)>;

  static bool preload(asset::AssetScope &assets);

private:
  enum class State {
    Entering,
    Idle,
    Leaving,
  };

  struct SlotVisual {
    float x = 0.0f;
    float y = 0.0f;
    float fromX = 0.0f;
    float fromY = 0.0f;
    float toX = 0.0f;
    float toY = 0.0f;
    float moveElapsed = 0.0f;
    float moveDuration = 0.0f;
    float moveDelay = 0.0f;

    float highlightEase = 0.0f;
    float highlightDelay = 0.0f;

    float selectedEase = 0.0f;
    float selectedFrom = 0.0f;
    float selectedTo = 0.0f;
    float selectedElapsed = 0.0f;
    float selectedDuration = 0.0f;

    bool visible = false;
  };

  State state = State::Entering;
  float stateTime = 0.0f;
  float time = 0.0f;
  float inputDelay = 0.0f;

  std::array<FileSelectSlot, SLOT_COUNT> slots;
  std::array<SlotVisual, SLOT_COUNT> visuals;
  int slotIndex = 0;
  bool slotSelected = false;
  bool hasSlots = false;
  bool deleting = false;
  bool startingGame = false;
  int buttonIndex = 0;
  int deleteIndex = 1;

  float deletingEase = 0.0f;
  float failedDeleteEase = 0.0f;
  float failedDeleteTimer = 0.0f;
  float screenFlash = 0.0f;

  float selectionFlashTime = 0.0f;
  bool selectionFlashAlternate = false;

  animation::Wiggler wiggler;

  render::BitmapFont *font = nullptr;
  render::BitmapFont *buttonFont = nullptr;
  render::Texture *portrait = nullptr;

  const render::Subtexture *cardSprite = nullptr;
  const render::Subtexture *ticketSprite = nullptr;
  const render::Subtexture *portraitOverlaySprite = nullptr;
  const render::Subtexture *skullSprite = nullptr;
  const render::Subtexture *xSprite = nullptr;

  SlotLoader loadSlot;
  StartHandler startHandler;
  DeleteHandler deleteHandler;
  CancelHandler cancelHandler;
  SoundHandler soundHandler;

  void playSound(const char *path) const;
  bool canAcceptInput() const;
  bool isSlotAnimating(int index) const;

  void handleUp();
  void handleDown();
  void handleConfirm();
  void handleCancel();

  void moveSlot(int index, float x, float y, float delay = 0.0f);
  void animateSelected(int index, float target);
  void selectSlot(bool resetButton);
  void unselectSlot();
  void startSelectedSlot();
  void startDeleting();
  void confirmDelete();
  void returnToMenu();

  void updateVisuals(float dt);
  void updateAnimation(float dt);

  int getButtonCount() const;
  const char *getButtonLabel(int index) const;
  float getButtonScale(int index) const;

  void drawSlot(render::Canvas2D &canvas, int index) const;
  void drawTicket(render::Canvas2D &canvas, const FileSelectSlot &slot,
                  float centerX, float centerY) const;
  void drawCard(render::Canvas2D &canvas, const FileSelectSlot &slot,
                float centerX, float centerY, float alpha) const;
  void drawPortrait(render::Canvas2D &canvas, float centerX, float centerY,
                    float alpha) const;
  void drawButtons(render::Canvas2D &canvas, const SlotVisual &visual) const;
  void drawDeleteConfirmation(render::Canvas2D &canvas) const;

public:
  FileSelectLayer(SlotLoader loadSlot, StartHandler startHandler,
                  DeleteHandler deleteHandler, CancelHandler cancelHandler,
                  SoundHandler soundHandler);
  ~FileSelectLayer() override;

  bool onLoad(scene::SceneLayerContext &context) override;

  void onEnter() override;

  void update(double dt) override;

  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game

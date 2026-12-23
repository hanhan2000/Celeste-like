#pragma once

#include "engine/animation/wiggler.h"
#include "engine/scene/scene_layer.h"
#include "game/scene/overworld/file_select/assist_mode_panel.h"
#include "game/scene/overworld/file_select/name_entry_panel.h"

#include <array>
#include <functional>
#include <string>
#include <vector>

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
  bool assistMode = false;
  bool variantMode = false;
};

struct FileSelectCallbacks {
  std::function<FileSelectSlot(int)> loadSlot;
  std::function<bool(int, const FileSelectSlot &)> startHandler;
  std::function<bool(int)> deleteHandler;
  std::function<void()> cancelHandler;
  std::function<void(const char *)> soundHandler;
  std::function<bool()> isVariantUnlocked;
};

class FileSelectLayer : public scene::SceneLayer {
public:
  static constexpr int SLOT_COUNT = 3;

  static bool preload(asset::AssetScope &assets);

private:
  enum class State {
    Entering,
    Idle,
    Leaving,
  };

  enum class Overlay {
    None,
    Delete,
    Rename,
    Assist,
  };

  enum class SlotAction {
    Continue,
    NewGame,
    Rename,
    Assist,
    Variant,
    Delete,
  };

  struct Button {
    SlotAction action = SlotAction::Continue;
    std::string label;
    float scale = 1.0f;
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
  std::vector<Button> buttons;
  int slotIndex = 0;
  bool slotSelected = false;
  bool hasSlots = false;
  Overlay overlay = Overlay::None;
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
  NameEntryPanel nameEntry;
  AssistModePanel assistPanel;

  render::BitmapFont *font = nullptr;
  render::BitmapFont *buttonFont = nullptr;
  render::Texture *portrait = nullptr;

  const render::Subtexture *cardSprite = nullptr;
  const render::Subtexture *ticketSprite = nullptr;
  const render::Subtexture *portraitOverlaySprite = nullptr;
  const render::Subtexture *assistSprite = nullptr;
  const render::Subtexture *variantsSprite = nullptr;
  const render::Subtexture *skullSprite = nullptr;
  const render::Subtexture *xSprite = nullptr;

  FileSelectCallbacks callbacks;
  std::function<void()> leaveHandler;

  void playSound(const char *path) const;
  bool canAcceptInput() const;
  bool isSlotAnimating(int index) const;
  bool isVariantUnlocked() const;

  void handleUp();
  void handleDown();
  void handleLeft();
  void handleRight();
  void handleConfirm();
  void handleCancel();

  void moveSlot(int index, float x, float y, float delay = 0.0f);
  void animateSelected(int index, float target);
  void selectSlot(bool resetButton);
  void unselectSlot();
  void rebuildButtons();
  void activateButton(SlotAction action);
  void startSelectedSlot();
  void startRenaming();
  void startAssistMode();
  void toggleVariant();
  void startDeleting();
  void confirmDelete();
  void returnToMenu();

  void updateVisuals(float dt);
  void updateAnimation(float dt);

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
  enum class LeaveDirection {
    Left,
    Right,
  };

  explicit FileSelectLayer(FileSelectCallbacks callbacks);
  ~FileSelectLayer() override;

  // 滑出全部存档槽位（0.25s，槽位间 0.02s 错开），结束后触发 onFinished。
  void leave(LeaveDirection direction, std::function<void()> onFinished);

  bool onLoad(scene::SceneLayerContext &context) override;

  void onEnter() override;

  void update(double dt) override;

  bool isExiting() const override { return this->state == State::Leaving; }

  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game

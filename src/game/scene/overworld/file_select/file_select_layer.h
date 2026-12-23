#pragma once

#include "engine/animation/wiggler.h"
#include "engine/scene/scene_layer.h"
#include "game/scene/overworld/file_select/assist_mode_panel.h"
#include "game/scene/overworld/file_select/file_select_types.h"
#include "game/scene/overworld/file_select/file_select_view.h"
#include "game/scene/overworld/file_select/name_entry_panel.h"

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::scene {
class SceneLayerContext;
} // namespace celeste::scene

namespace celeste::game {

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
  static constexpr int SLOT_COUNT = FILE_SELECT_SLOT_COUNT;

  static bool preload(asset::AssetScope &assets);

private:
  enum class State {
    Entering,
    Idle,
    Leaving,
  };

  State state = State::Entering;
  float stateTime = 0.0f;
  float time = 0.0f;
  float inputDelay = 0.0f;

  std::array<FileSelectSlot, SLOT_COUNT> slots;
  std::array<FileSelectSlotVisual, SLOT_COUNT> visuals;
  std::vector<FileSelectButton> buttons;
  int slotIndex = 0;
  bool slotSelected = false;
  bool hasSlots = false;
  FileSelectOverlay overlay = FileSelectOverlay::None;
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
  FileSelectView view;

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
  void activateButton(FileSelectSlotAction action);
  void startSelectedSlot();
  void startRenaming();
  void startAssistMode();
  void toggleVariant();
  void startDeleting();
  void confirmDelete();
  void returnToMenu();

  void updateVisuals(float dt);
  void updateAnimation(float dt);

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

#pragma once

#include "game/scene/overworld/file_select/file_select_types.h"

#include <array>
#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class BitmapFont;
class Canvas2D;
class Subtexture;
class Texture;
} // namespace celeste::render

namespace celeste::game {

class AssistModePanel;
class NameEntryPanel;

struct FileSelectViewState {
  const std::array<FileSelectSlot, FILE_SELECT_SLOT_COUNT> &slots;
  const std::array<FileSelectSlotVisual, FILE_SELECT_SLOT_COUNT> &visuals;
  const std::vector<FileSelectButton> &buttons;
  const NameEntryPanel *nameEntry;
  const AssistModePanel *assistPanel;
  int slotIndex;
  int buttonIndex;
  int deleteIndex;
  FileSelectOverlay overlay;
  bool selectionFlashAlternate;
  float deletingEase;
  float failedDeleteEase;
  float failedDeleteTimer;
  float screenFlash;
  float time;
  float wiggle;
};

class FileSelectView {
private:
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

  void drawSlot(render::Canvas2D &canvas, const FileSelectViewState &state,
                int index) const;
  void drawTicket(render::Canvas2D &canvas, const FileSelectSlot &slot,
                  float centerX, float centerY) const;
  void drawCard(render::Canvas2D &canvas, const FileSelectSlot &slot,
                float centerX, float centerY, float alpha) const;
  void drawPortrait(render::Canvas2D &canvas, float centerX, float centerY,
                    float alpha) const;
  void drawButtons(render::Canvas2D &canvas,
                   const FileSelectViewState &state,
                   const FileSelectSlotVisual &visual) const;
  void drawDeleteConfirmation(render::Canvas2D &canvas,
                              const FileSelectViewState &state) const;

public:
  static bool preload(asset::AssetScope &assets);
  bool load(asset::AssetScope &assets);
  void draw(render::Canvas2D &canvas, const FileSelectViewState &state) const;
};

} // namespace celeste::game

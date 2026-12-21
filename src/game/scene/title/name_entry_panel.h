#pragma once

#include "engine/animation/wiggler.h"

#include <functional>
#include <string>

namespace celeste::render {
class BitmapFont;
class Canvas2D;
} // namespace celeste::render

namespace celeste::game {

class NameEntryPanel {
public:
  using AcceptHandler = std::function<void(const std::string &)>;
  using CancelHandler = std::function<void()>;

  NameEntryPanel();

  void open(std::string initialName, AcceptHandler onAccept,
            CancelHandler onCancel);

  void handleUp();
  void handleDown();
  void handleLeft();
  void handleRight();
  void handleConfirm();
  void handleCancel();

  void update(float dt);
  void draw(render::Canvas2D &canvas, const render::BitmapFont &font,
            const render::BitmapFont &buttonFont) const;

private:
  static constexpr int NAME_MAX_LENGTH = 12;
  static constexpr int LETTER_ROWS = 2;
  static constexpr int LETTER_COLUMNS = 13;
  static constexpr int OPTION_COUNT = 4;

  bool opened = false;
  std::string name;
  int letterRow = 0;
  int letterColumn = 0;
  int optionIndex = 0;
  bool selectingOptions = false;
  float time = 0.0f;
  float openEase = 0.0f;

  animation::Wiggler wiggler;
  AcceptHandler acceptHandler;
  CancelHandler cancelHandler;

  void accept();
  void cancel();
  void append(char ch);
  void backspace();
  bool isOptionEnabled(int index) const;
  void close();
};

} // namespace celeste::game

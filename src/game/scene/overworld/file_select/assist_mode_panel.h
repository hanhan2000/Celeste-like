#pragma once

#include "engine/animation/wiggler.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace celeste::render {
class BitmapFont;
class Canvas2D;
} // namespace celeste::render

namespace celeste::game {

class AssistModePanel {
public:
  using FinishHandler = std::function<void(std::optional<bool>)>;

  AssistModePanel();

  void open(bool currentlyEnabled, FinishHandler onFinish);

  void handleLeft();
  void handleRight();
  void handleUp();
  void handleDown();
  void handleConfirm();
  void handleCancel();

  void update(float dt);
  void draw(render::Canvas2D &canvas, const render::BitmapFont &font,
            const render::BitmapFont &buttonFont) const;

private:
  bool opened = false;
  std::vector<std::string> pages;
  int pageIndex = 0;
  int questionIndex = 1;
  float fade = 0.0f;
  float contentEase = 1.0f;
  float time = 0.0f;

  animation::Wiggler wiggler;
  FinishHandler finishHandler;

  bool isQuestionPage() const;
  void showPage(int index);
  void finish(std::optional<bool> enabled);
};

} // namespace celeste::game

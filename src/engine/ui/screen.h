#pragma once

class Canvas2D;
class ScreenContext;

class Screen {
public:
  virtual ~Screen() = default;

  Screen(const Screen &) = delete;
  Screen &operator=(const Screen &) = delete;

  virtual bool onLoad(ScreenContext &context) = 0;

  virtual void onEnter() = 0;

  virtual void onExit() = 0;

  virtual void update(double dt) = 0;

  virtual void draw(Canvas2D &canvas) const = 0;

protected:
  Screen() = default;
};

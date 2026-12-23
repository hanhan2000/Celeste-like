#pragma once

namespace celeste::game {

class PlayerInput {
private:
  bool left = false;
  bool right = false;
  bool up = false;
  bool down = false;
  bool grab = false;
  bool jump = false;
  bool jumpPressed = false;
  bool dashPressed = false;

public:
  bool getLeft() const { return this->left; }
  void setLeft(bool value) { this->left = value; }

  bool getRight() const { return this->right; }
  void setRight(bool value) { this->right = value; }

  bool getUp() const { return this->up; }
  void setUp(bool value) { this->up = value; }

  bool getDown() const { return this->down; }
  void setDown(bool value) { this->down = value; }

  bool getGrab() const { return this->grab; }
  void setGrab(bool value) { this->grab = value; }

  bool getJump() const { return this->jump; }
  void setJump(bool value) { this->jump = value; }

  void setJumpPressed(bool value) { this->jumpPressed = value; }

  bool consumeJumpPressed() {
    if (!this->jumpPressed)
      return false;

    this->jumpPressed = false;
    return true;
  }

  void setDashPressed(bool value) { this->dashPressed = value; }

  bool consumeDashPressed() {
    if (!this->dashPressed)
      return false;

    this->dashPressed = false;
    return true;
  }
};

} // namespace celeste::game

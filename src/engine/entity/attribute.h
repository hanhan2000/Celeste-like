#pragma once

class Attribute {
protected:
  float moveSpeed = 0.0f;
  float jumpSpeed = 0.0f;

public:
  virtual ~Attribute() = default;

  virtual float getMoveSpeed() const = 0;
  virtual void setMoveSpeed(float moveSpeed) = 0;

  virtual float getJumpSpeed() const = 0;
  virtual void setJumpSpeed(float jumpSpeed) = 0;
};

class SimpleAttribute : public Attribute {
public:
  float getMoveSpeed() const override { return this->moveSpeed; }
  void setMoveSpeed(float moveSpeed) override { this->moveSpeed = moveSpeed; }

  float getJumpSpeed() const override { return this->jumpSpeed; }
  void setJumpSpeed(float jumpSpeed) override { this->jumpSpeed = jumpSpeed; }
};

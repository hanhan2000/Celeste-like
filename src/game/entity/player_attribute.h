#pragma once

#include "engine/entity/attribute.h"

class PlayerAttribute : public SimpleAttribute {
private:
  float maxFallSpeed = 160.0f;
  float wallSlideStartMax = 20.0f;
  float wallSlideTime = 1.2f;

  int maxDashes = 1;

  float dashSpeed = 240.0f;
  float endDashSpeed = 160.0f;
  float endDashUpMult = .75f;
  float dashTime = .15f;
  float dashCooldown = .2f;
  float dashRefillCooldown = .1f;

  float dashBufferTime = .1f;
  float jumpBufferTime = .1f;
  float jumpGraceTime = .1f;

public:
  PlayerAttribute() {
    this->moveSpeed = 90.0f;
    this->jumpSpeed = 105.0f;
  }

  float getMaxFallSpeed() const { return this->maxFallSpeed; }
  float getWallSlideStartMax() const { return this->wallSlideStartMax; }
  float getWallSlideTime() const { return this->wallSlideTime; }

  int getMaxDashes() const { return this->maxDashes; }

  float getDashSpeed() const { return this->dashSpeed; }
  float getEndDashSpeed() const { return this->endDashSpeed; }
  float getEndDashUpMult() const { return this->endDashUpMult; }
  float getDashTime() const { return this->dashTime; }
  float getDashCooldown() const { return this->dashCooldown; }
  float getDashRefillCooldown() const { return this->dashRefillCooldown; }

  float getDashBufferTime() const { return this->dashBufferTime; }
  float getJumpBufferTime() const { return this->jumpBufferTime; }
  float getJumpGraceTime() const { return this->jumpGraceTime; }
};

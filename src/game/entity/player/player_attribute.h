#pragma once

namespace celeste::game {

class PlayerAttribute {
private:
  float moveSpeed = 90.0f;
  float jumpSpeed = 105.0f;

  float maxFallSpeed = 160.0f;
  float wallSlideStartMax = 20.0f;
  float wallSlideTime = 1.2f;
  float duckFriction = 500.0f;

  float climbMaxStamina = 110.0f;
  float climbUpCost = 100.0f / 2.2f;
  float climbStillCost = 100.0f / 10.0f;
  float climbTiredThreshold = 20.0f;
  float climbUpSpeed = -45.0f;
  float climbDownSpeed = 80.0f;
  float climbAccel = 900.0f;
  float climbGrabYMult = .2f;
  float climbNoMoveTime = .1f;
  float climbSlipSpeed = 30.0f;
  float climbHopX = 100.0f;
  float climbHopY = -120.0f;
  float climbHopForceTime = .2f;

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

  float jumpHBoost = 40.0f;
  float varJumpTime = .2f;

  float wallJumpCheckDist = 3.0f;
  float wallJumpForceTime = .16f;
  float wallJumpHSpeed = 130.0f;

  float climbJumpCost = 110.0f / 4.0f;

public:
  float getMoveSpeed() const { return this->moveSpeed; }
  void setMoveSpeed(float moveSpeed) { this->moveSpeed = moveSpeed; }

  float getJumpSpeed() const { return this->jumpSpeed; }
  void setJumpSpeed(float jumpSpeed) { this->jumpSpeed = jumpSpeed; }

  float getMaxFallSpeed() const { return this->maxFallSpeed; }
  float getWallSlideStartMax() const { return this->wallSlideStartMax; }
  float getWallSlideTime() const { return this->wallSlideTime; }
  float getDuckFriction() const { return this->duckFriction; }

  float getClimbMaxStamina() const { return this->climbMaxStamina; }
  float getClimbUpCost() const { return this->climbUpCost; }
  float getClimbStillCost() const { return this->climbStillCost; }
  float getClimbTiredThreshold() const { return this->climbTiredThreshold; }
  float getClimbUpSpeed() const { return this->climbUpSpeed; }
  float getClimbDownSpeed() const { return this->climbDownSpeed; }
  float getClimbAccel() const { return this->climbAccel; }
  float getClimbGrabYMult() const { return this->climbGrabYMult; }
  float getClimbNoMoveTime() const { return this->climbNoMoveTime; }
  float getClimbSlipSpeed() const { return this->climbSlipSpeed; }
  float getClimbHopX() const { return this->climbHopX; }
  float getClimbHopY() const { return this->climbHopY; }
  float getClimbHopForceTime() const { return this->climbHopForceTime; }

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

  float getJumpHBoost() const { return this->jumpHBoost; }
  float getVarJumpTime() const { return this->varJumpTime; }

  float getWallJumpCheckDist() const { return this->wallJumpCheckDist; }
  float getWallJumpForceTime() const { return this->wallJumpForceTime; }
  float getWallJumpHSpeed() const { return this->wallJumpHSpeed; }

  float getClimbJumpCost() const { return this->climbJumpCost; }
};

} // namespace celeste::game

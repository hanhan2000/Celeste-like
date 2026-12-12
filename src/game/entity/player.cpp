#include "game/entity/player.h"
#include "engine/asset/animation.h"
#include "engine/asset/texture.h"
#include "engine/physics/vec.h"

void Player::update(float dt) { float MOVE_SPEED = 90.0f; }

void Player::draw(Paint &paint) {
  this->animationManager->play(this->state);

  const Frame *frame = this->animationManager->getCurrentFrame();
  if (frame == nullptr)
    return;

  Subtexture subtexture = frame->getSubtexture();

  Texture *texture = subtexture.getTexture();
  const Vec2 &pos = this->getBody()->getPosition();
  const Vec2 &size = this->getBody()->getSize();

  const float canvasX =
      pos.getX() + (size.getX() - subtexture.getSourceWidth()) * .5f;
  const float canvasY =
      pos.getY() + (size.getY() - subtexture.getSourceHeight());

  const float x = canvasX + subtexture.getOffsetX();
  const float y = canvasY + subtexture.getOffsetY();

  const float texWidth = texture->getWidth();
  const float texHeight = texture->getHeight();

  paint.drawRegion(texture->getId(), x, y, subtexture.getWidth(),
                   subtexture.getHeight(), subtexture.getX() / texWidth,
                   subtexture.getY() / texHeight,
                   (subtexture.getX() + subtexture.getWidth()) / texWidth,
                   (subtexture.getY() + subtexture.getHeight()) / texHeight);
}

Vec2 Player::getCenter() const { return {0, 0}; }

Vec2 Player::getFoot() const { return {0, 0}; }

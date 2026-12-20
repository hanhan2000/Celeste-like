#include "game/entity/decorator/flutter_bird.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/animation.h"
#include "game/render/depth.h"

namespace celeste::game {

using namespace celeste::animation;
using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;
using namespace celeste::scene;

FlutterBird::FlutterBird(const Vec2 &position) {
  this->getTransform().setPosition(position);
}

void FlutterBird::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Animation *idle = scene->getAssets().load<Animation>(
      "animation/flutterbird/idle.json");
  if (idle == nullptr)
    return;

  this->animationPlayer.play(idle);
}

void FlutterBird::update(float dt) { this->animationPlayer.update(dt); }

void FlutterBird::draw(Canvas2D &canvas) {
  const Frame *frame = this->animationPlayer.getCurrentFrame();
  if (frame == nullptr)
    return;

  const Subtexture subtexture = frame->getSubtexture();
  canvas.draw(subtexture,
              this->getX() - subtexture.getSourceWidth() * 0.5f,
              this->getY() - subtexture.getSourceHeight(), Color::WHITE,
              static_cast<int>(GameDepth::FlutterBird));
}

} // namespace celeste::game

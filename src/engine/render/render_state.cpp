#include "engine/render/render_state.h"

#include <glad/gl.h>

void RenderState::apply() const {
  if (this->depthTest)
    glEnable(GL_DEPTH_TEST);
  else
    glDisable(GL_DEPTH_TEST);

  glDepthMask(this->depthWrite ? GL_TRUE : GL_FALSE);

  if (this->cull == CullMode::None) {
    glDisable(GL_CULL_FACE);
  } else {
    glEnable(GL_CULL_FACE);
    glCullFace(this->cull == CullMode::Back ? GL_BACK : GL_FRONT);
  }

  if (this->blend) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  } else {
    glDisable(GL_BLEND);
  }
}

#include "render_target.h"
#include <cstdio>
#include <glad/gl.h>

bool RenderTarget::create(int width, int height, bool linear) {
  this->destroy();

  glGenFramebuffers(1, &this->fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);

  glGenTextures(1, &this->colorTexture);
  glBindTexture(GL_TEXTURE_2D, this->colorTexture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, nullptr);

  const int filter = linear ? GL_LINEAR : GL_NEAREST;
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         this->colorTexture, 0);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::fprintf(stderr, "FBO 创建失败\n");
    this->destroy();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return false;
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  this->width = width;
  this->height = height;

  return true;
}

void RenderTarget::destroy() {
  if (this->colorTexture != 0) {
    glDeleteTextures(1, &this->colorTexture);
    this->colorTexture = 0;
  }

  if (this->fbo != 0) {
    glDeleteFramebuffers(1, &this->fbo);
    this->fbo = 0;
  }

  this->width = 0;
  this->height = 0;
}

void RenderTarget::bind() const {
  glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);
  glViewport(0, 0, this->width, this->height);
}

void RenderTarget::unbind() { glBindFramebuffer(GL_FRAMEBUFFER, 0); }

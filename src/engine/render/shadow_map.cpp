#include "engine/render/shadow_map.h"

#include <cstdio>
#include <glad/gl.h>

bool ShadowMap::create(int size) {
  this->destroy();

  glGenFramebuffers(1, &this->fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);

  glGenTextures(1, &this->depthTexture);
  glBindTexture(GL_TEXTURE_2D, this->depthTexture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0,
               GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
  const float borderColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
  glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                         this->depthTexture, 0);
  glDrawBuffer(GL_NONE);
  glReadBuffer(GL_NONE);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::fprintf(stderr, "ShadowMap FBO 创建失败\n");
    this->destroy();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return false;
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  this->size = size;
  return true;
}

void ShadowMap::destroy() {
  if (this->depthTexture != 0) {
    glDeleteTextures(1, &this->depthTexture);
    this->depthTexture = 0;
  }

  if (this->fbo != 0) {
    glDeleteFramebuffers(1, &this->fbo);
    this->fbo = 0;
  }

  this->size = 0;
}

void ShadowMap::bind() const {
  glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);
  glViewport(0, 0, this->size, this->size);
}

void ShadowMap::unbind() const { glBindFramebuffer(GL_FRAMEBUFFER, 0); }

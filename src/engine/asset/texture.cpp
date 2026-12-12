#include "texture.h"
#include "engine/asset/asset.h"

#include <glad/gl.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

Texture::~Texture() {
  if (this->id != 0) {
    glDeleteTextures(1, &this->id);
    this->id = 0;
  }
}

bool Texture::load(AssetManager &assetManager, const std::string &path) {
  if (path.empty())
    return false;

  int width = 0, height = 0, channels = 0;
  unsigned char *pixels =
      stbi_load(path.c_str(), &width, &height, &channels, 4);

  if (!pixels) {
    std::fprintf(stderr, "无法加载纹理: %s (%s)", path.c_str(),
                 stbi_failure_reason());
    return false;
  }

  glGenTextures(1, &this->id);
  glBindTexture(GL_TEXTURE_2D, this->id);

  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, pixels);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  glBindTexture(GL_TEXTURE_2D, 0);

  stbi_image_free(pixels);

  this->width = width;
  this->height = height;

  return true;
}

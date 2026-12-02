#include "animation.h"

#include <cstdio>
#include <stb_image.h>

Texture::~Texture() {
  this->pixels = nullptr;
  this->width = 0;
  this->height = 0;
}

bool Texture::load(std::string path) {
  if (path.empty())
    return false;

  int width = 0, height = 0, channels = 0;
  this->pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);

  if (!this->pixels) {
    std::fprintf(stderr, "无法加载纹理: %s (%s)", path.c_str(),
                 stbi_failure_reason());
    return false;
  }

  this->width = width;
  this->height = height;

  return true;
}

#pragma once

#include "asset.h"

class Texture : public Asset {
private:
  unsigned int id = 0;

  int width = 0;
  int height = 0;

public:
  static constexpr const char *TYPE_NAME = "texture";

  Texture() = default;
  ~Texture();

  Texture(const Texture &) = delete;
  Texture &operator=(const Texture &) = delete;

  unsigned const int getId() const { return this->id; };

  int getWidth() const { return this->width; }

  int getHeight() const { return this->height; }

  bool load(const std::string &path) override;
};

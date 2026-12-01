#pragma once

#include <string>

class Texture {
private:
  unsigned int id = 0;
  int width = 0;
  int height = 0;

public:
  Texture() = default;
  Texture(const Texture &) = delete;
  Texture &operator=(const Texture &) = delete;
  ~Texture();

  bool load(const std::string &path);
  void destroy();

  void bind(int unit) const;

  unsigned int getId() const;
  int getWidth() const;
  int getHeight() const;
};

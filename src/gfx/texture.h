#pragma once

#include <string>

class Texture {
private:
  unsigned int id = 0;
  int width = 0;
  int height = 0;

public:
  Texture() = default;
  ~Texture();

  bool load(const std::string &path);
  void destroy();

  void bind(int unit) const;

  int getWidth();
  int getHeight();
};

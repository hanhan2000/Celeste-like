#pragma once

#include <string>

class Shader {
private:
  unsigned int program = 0;

  static unsigned int compile(unsigned int type, const std::string &source);
  static bool readFile(const std::string &path, std::string &out);

public:
  bool load(const std::string &vertexPath, const std::string &fragmentPath);

  void use() const;

  void destroy();
};

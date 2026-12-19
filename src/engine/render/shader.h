#pragma once

#include "engine/math/mat3.h"
#include "engine/math/mat4.h"
#include "engine/math/vec.h"

#include <string>
#include <unordered_map>

class Shader {
private:
  unsigned int program = 0;

  mutable std::unordered_map<std::string, int> locations;

  static unsigned int compile(unsigned int type, const std::string &source);
  static bool readFile(const std::string &path, std::string &out);

  int getLocation(const char *name) const;

public:
  Shader() = default;

  Shader(const Shader &) = delete;
  Shader &operator=(const Shader &) = delete;

  bool load(const std::string &vertexPath, const std::string &fragmentPath);

  void use() const;

  void destroy();

  void setInt(const char *name, int value) const;
  void setFloat(const char *name, float value) const;
  void setVec2(const char *name, float x, float y) const;
  void setVec3(const char *name, const Vec3 &value) const;
  void setVec4(const char *name, float x, float y, float z, float w) const;
  void setMat3(const char *name, const Mat3 &value) const;
  void setMat4(const char *name, const Mat4 &value) const;
};

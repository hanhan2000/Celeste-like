#include "shader.h"

#include <cstdio>
#include <fstream>
#include <glad/gl.h>
#include <sstream>

unsigned int Shader::compile(unsigned int type, const std::string &source) {
  unsigned int shader = glCreateShader(type);
  const char *code = source.c_str();
  glShaderSource(shader, 1, &code, nullptr);
  glCompileShader(shader);

  int ok = GL_FALSE;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
  if (ok == GL_TRUE)
    return shader;

  char log[1024];
  glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
  std::fprintf(stderr, "shader 编译失败: \n%s\n", log);

  glDeleteShader(shader);
  return 0;
}

bool Shader::readFile(const std::string &path, std::string &out) {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开 shader 文件: %s\n", path.c_str());
    return false;
  }

  std::ostringstream buffer;
  buffer << file.rdbuf();
  out = buffer.str();
  return true;
}

int Shader::getLocation(const char *name) const {
  const auto it = this->locations.find(name);
  if (it != this->locations.end())
    return it->second;

  const int location = glGetUniformLocation(this->program, name);
  this->locations.emplace(name, location);
  return location;
}

bool Shader::load(const std::string &vertexPath,
                  const std::string &fragmentPath) {
  this->destroy();

  std::string vertexSource;
  if (!Shader::readFile(vertexPath, vertexSource))
    return false;

  std::string fragmentSource;
  if (!Shader::readFile(fragmentPath, fragmentSource))
    return false;

  unsigned int vertexShader = Shader::compile(GL_VERTEX_SHADER, vertexSource);
  if (vertexShader == 0)
    return false;

  unsigned int fragmentShader =
      Shader::compile(GL_FRAGMENT_SHADER, fragmentSource);
  if (fragmentShader == 0) {
    glDeleteShader(vertexShader);
    return false;
  }

  this->program = glCreateProgram();
  glAttachShader(this->program, vertexShader);
  glAttachShader(this->program, fragmentShader);
  glLinkProgram(this->program);

  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);

  int ok = GL_FALSE;
  glGetProgramiv(this->program, GL_LINK_STATUS, &ok);

  if (ok == GL_TRUE)
    return true;

  char log[1024];
  glGetProgramInfoLog(this->program, sizeof(log), nullptr, log);
  std::fprintf(stderr, "shader 程序链接失败: %s\n", log);

  glDeleteProgram(this->program);
  this->program = 0;
  return false;
}

void Shader::use() const { glUseProgram(this->program); }

void Shader::destroy() {
  if (this->program == 0)
    return;

  glDeleteProgram(this->program);
  this->program = 0;
  this->locations.clear();
}

void Shader::setInt(const char *name, int value) const {
  const int location = this->getLocation(name);
  if (location >= 0)
    glUniform1i(location, value);
}

void Shader::setFloat(const char *name, float value) const {
  const int location = this->getLocation(name);
  if (location >= 0)
    glUniform1f(location, value);
}

void Shader::setVec2(const char *name, float x, float y) const {
  const int location = this->getLocation(name);
  if (location >= 0)
    glUniform2f(location, x, y);
}

void Shader::setVec3(const char *name, const Vec3 &value) const {
  const int location = this->getLocation(name);
  if (location >= 0)
    glUniform3f(location, value.x, value.y, value.z);
}

void Shader::setVec4(const char *name, float x, float y, float z,
                     float w) const {
  const int location = this->getLocation(name);
  if (location >= 0)
    glUniform4f(location, x, y, z, w);
}

void Shader::setMat3(const char *name, const Mat3 &value) const {
  const int location = this->getLocation(name);
  if (location >= 0)
    glUniformMatrix3fv(location, 1, GL_FALSE, value.data());
}

void Shader::setMat4(const char *name, const Mat4 &value) const {
  const int location = this->getLocation(name);
  if (location >= 0)
    glUniformMatrix4fv(location, 1, GL_FALSE, value.data());
}

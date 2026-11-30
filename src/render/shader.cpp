#include "shader.h"
#include <cstdio>
#include <fstream>
#include <glad/gl.h>
#include <sstream>

#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>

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

bool Shader::load(const std::string &vertexPath,
                  const std::string &fragmentPath) {
  std::string vertexSource;
  if (!Shader::readFile(vertexPath, vertexSource))
    return false;

  std::string fragmentSource;
  if (!Shader::readFile(fragmentPath, fragmentSource))
    return false;

  unsigned int vertexShader = Shader::compile(GL_VERTEX_SHADER, vertexSource);
  if (vertexShader == 0)
    return 0;

  unsigned int fragmentShader =
      Shader::compile(GL_FRAGMENT_SHADER, fragmentSource);
  if (fragmentShader == 0) {
    glDeleteShader(vertexShader);
    return 0;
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
}

void Shader::setInt(const char *name, int value) const {
  glUniform1i(glGetUniformLocation(this->program, name), value);
}

void Shader::setVec2(const char *name, float x, float y) const {
  glUniform2f(glGetUniformLocation(this->program, name), x, y);
}

void Shader::setVec4(const char *name, float x, float y, float z,
                     float w) const {
  glUniform4f(glGetUniformLocation(this->program, name), x, y, z, w);
}

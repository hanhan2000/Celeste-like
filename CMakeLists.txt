cmake_minimum_required(VERSION 3.16)
project(Celeste-like VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glad REQUIRED)
find_package(stb REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(Celeste-like
  src/main.cpp

  src/window/window.cpp
  src/window/window.h

  src/render/shader.cpp
  src/render/shader.h
  src/render/texture.cpp
  src/render/texture.h
  src/render/renderer.cpp
  src/render/renderer.h

  src/core/game.cpp
  src/core/game.h

  src/component/component.cpp
  src/component/component.h

  src/entity/entity.cpp
  src/entity/entity.h
  src/entity/player.cpp
  src/entity/player.h

  src/animation/animation.cpp
  src/animation/animation.h
)

target_compile_definitions(Celeste-like PRIVATE
  CELESTE_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
  GLFW_INCLUDE_NONE
)

target_link_libraries(Celeste-like PRIVATE
  OpenGL::OpenGL
  glfw
  glad::glad
  stb::stb
  nlohmann_json::nlohmann_json
)

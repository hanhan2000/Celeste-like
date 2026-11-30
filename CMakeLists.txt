cmake_minimum_required(VERSION 3.16)
project(Celeste-like VERSION 1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glad REQUIRED)

add_executable(Celeste-like
  src/main.cpp

  src/window/window.cpp
  src/window/window.h

  src/gfx/shader.cpp
  src/gfx/shader.h

  src/core/game.cpp
  src/core/game.h
)

target_compile_definitions(Celeste-like PRIVATE
  CELESTE_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

target_link_libraries(Celeste-like PRIVATE
  OpenGL::OpenGL
  glfw
  glad::glad
)

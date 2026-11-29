cmake_minimum_required(VERSION 3.16)
project(Celeste-like VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

add_executable(Celeste-like
  src/main.cpp

  src/window/window.cpp
  src/window/window.h
)

target_link_libraries(Celeste-like PRIVATE
  OpenGL::OpenGL
  glfw
)

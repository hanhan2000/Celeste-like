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
  src/render/renderer.cpp
  src/render/renderer.h
  src/render/paint.cpp
  src/render/paint.h

  src/asset/asset.cpp
  src/asset/asset.h
  src/asset/animation.cpp
  src/asset/animation.h
  src/asset/texture.cpp
  src/asset/texture.h
  src/asset/map_asset.cpp
  src/asset/map_asset.h
  src/asset/tileset.cpp
  src/asset/tileset.h

  src/core/game.cpp
  src/core/game.h

  src/component/component.cpp
  src/component/component.h
  src/component/texture_component.cpp
  src/component/texture_component.h

  src/entity/entity.cpp
  src/entity/entity.h
  src/entity/player.cpp
  src/entity/player.h

  src/input/action.h
  src/input/controller.cpp
  src/input/controller.h
  src/input/mapping.cpp
  src/input/mapping.h

  src/scenes/scene.cpp
  src/scenes/scene.h
)

target_include_directories(Celeste-like PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# target_compile_options(Celeste-like PRIVATE -Wall -Wextra)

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

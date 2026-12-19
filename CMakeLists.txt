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
find_package(miniaudio REQUIRED)

add_library(engine STATIC
  src/engine/engine.cpp
  src/engine/engine.h

  src/engine/window/window.cpp
  src/engine/window/window.h

  src/engine/core/time.cpp
  src/engine/core/time.h
  src/engine/core/transform.h
  src/engine/core/transform.cpp
  src/engine/core/camera3d.h
  src/engine/core/viewport.cpp
  src/engine/core/viewport.h
  src/engine/core/camera.cpp
  src/engine/core/camera.h
  src/engine/core/camera_transition.cpp
  src/engine/core/camera_transition.h

  src/engine/math/vec.cpp
  src/engine/math/vec.h
  src/engine/math/quat.cpp
  src/engine/math/quat.h
  src/engine/math/mat3.cpp
  src/engine/math/mat3.h
  src/engine/math/mat4.cpp
  src/engine/math/mat4.h

  src/engine/event/event.h
  src/engine/event/entity_land.h
  src/engine/event/event_manager.h

  src/engine/service/service.h
  src/engine/service/service_host.cpp
  src/engine/service/service_host.h

  src/engine/render/shader.cpp
  src/engine/render/shader.h
  src/engine/render/color.h
  src/engine/render/renderer2d.cpp
  src/engine/render/renderer2d.h
  src/engine/render/renderer3d.cpp
  src/engine/render/renderer3d.h
  src/engine/render/render_service.cpp
  src/engine/render/render_service.h
  src/engine/render/canvas2d.cpp
  src/engine/render/canvas2d.h
  src/engine/render/canvas_item.cpp
  src/engine/render/canvas_item.h
  src/engine/render/render_frame.h
  src/engine/render/render_target.cpp
  src/engine/render/render_target.h
  src/engine/render/render_view.h
  src/engine/render/render_state.cpp
  src/engine/render/render_state.h
  src/engine/render/render_space.cpp
  src/engine/render/render_space.h
  src/engine/render/render_pipeline.h
  src/engine/render/canvas_pass.cpp
  src/engine/render/canvas_pass.h
  src/engine/render/forward_pass.cpp
  src/engine/render/forward_pass.h
  src/engine/render/composite_pass.cpp
  src/engine/render/composite_pass.h
  src/engine/render/lighting.cpp
  src/engine/render/lighting.h
  src/engine/render/mesh.cpp
  src/engine/render/mesh.h
  src/engine/render/material.cpp
  src/engine/render/material.h
  src/engine/render/mesh_instance.cpp
  src/engine/render/mesh_instance.h
  src/engine/render/shadow_map.cpp
  src/engine/render/shadow_map.h

  src/engine/physics/sweep.cpp
  src/engine/physics/sweep.h
  src/engine/physics/physics_defs.h
  src/engine/physics/physics_space.h
  src/engine/physics/shape2d.cpp
  src/engine/physics/shape2d.h
  src/engine/physics/shape3d.cpp
  src/engine/physics/shape3d.h
  src/engine/physics/collider2d.cpp
  src/engine/physics/collider2d.h
  src/engine/physics/collider3d.cpp
  src/engine/physics/collider3d.h
  src/engine/physics/body2d.cpp
  src/engine/physics/body2d.h
  src/engine/physics/body3d.cpp
  src/engine/physics/body3d.h
  src/engine/physics/character2d.cpp
  src/engine/physics/character2d.h
  src/engine/physics/character3d.cpp
  src/engine/physics/character3d.h
  src/engine/physics/collision2d.cpp
  src/engine/physics/collision2d.h
  src/engine/physics/collision3d.cpp
  src/engine/physics/collision3d.h
  src/engine/physics/broadphase.cpp
  src/engine/physics/broadphase.h
  src/engine/physics/queries.h
  src/engine/physics/listeners.h
  src/engine/physics/world2d.cpp
  src/engine/physics/world2d.h
  src/engine/physics/world3d.cpp
  src/engine/physics/world3d.h

  src/engine/particle/particle.h
  src/engine/particle/particle_manager.cpp
  src/engine/particle/particle_manager.h

  src/engine/asset/asset.cpp
  src/engine/asset/asset.h
  src/engine/asset/asset_scope.h
  src/engine/asset/bitmap_font.cpp
  src/engine/asset/bitmap_font.h
  src/engine/asset/texture.cpp
  src/engine/asset/texture.h

  src/engine/audio/audio_backend.h
  src/engine/audio/audio_clip.cpp
  src/engine/audio/audio_clip.h
  src/engine/audio/audio_decoder.h
  src/engine/audio/audio_manager.cpp
  src/engine/audio/audio_manager.h
  src/engine/audio/audio_output.h
  src/engine/audio/audio_types.h
  src/engine/audio/default_audio_backend.cpp
  src/engine/audio/default_audio_backend.h
  src/engine/audio/miniaudio_decoder.cpp
  src/engine/audio/miniaudio_decoder.h
  src/engine/audio/miniaudio_impl.cpp
  src/engine/audio/miniaudio_output.cpp
  src/engine/audio/miniaudio_output.h

  src/engine/animation/animation.cpp
  src/engine/animation/animation.h
  src/engine/animation/animation_machine.cpp
  src/engine/animation/animation_machine.h
  src/engine/animation/animation_parameter.cpp
  src/engine/animation/animation_parameter.h
  src/engine/animation/animation_player.cpp
  src/engine/animation/animation_player.h
  src/engine/animation/animation_state.h
  src/engine/animation/easing.cpp
  src/engine/animation/easing.h
  src/engine/animation/tween.h

  src/engine/component/component.cpp
  src/engine/component/component.h
  src/engine/component/texture_component.cpp
  src/engine/component/texture_component.h

  src/engine/entity/entity.cpp
  src/engine/entity/entity.h
  src/engine/entity/attribute.h
  src/engine/entity/state.h

  src/engine/input/action.h
  src/engine/input/key_code.h
  src/engine/input/input_context.h
  src/engine/input/input_router.cpp
  src/engine/input/input_router.h
  src/engine/input/mapping.cpp
  src/engine/input/mapping.h

  src/engine/ui/menu.cpp
  src/engine/ui/menu.h
  src/engine/ui/screen_fade.cpp
  src/engine/ui/screen_fade.h
  src/engine/ui/screen.h
  src/engine/ui/screen_context.h
  src/engine/ui/screen_stack.cpp
  src/engine/ui/screen_stack.h

  src/engine/scenes/scene.h
  src/engine/scenes/scene_context.h
  src/engine/scenes/scene_manager.cpp
  src/engine/scenes/scene_manager.h
)

target_include_directories(engine PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(engine PRIVATE
  GLFW_INCLUDE_NONE
  MA_NO_ENGINE
  MA_NO_RESOURCE_MANAGER
  MA_NO_ENCODING
  MA_NO_GENERATION
)

target_link_libraries(engine PRIVATE
  OpenGL::OpenGL
  glfw
  glad::glad
  stb::stb
  nlohmann_json::nlohmann_json
  miniaudio::miniaudio
)

add_executable(Celeste-like
  src/main.cpp

  src/game/game.cpp
  src/game/game.h
  src/game/physics_layers.h

  src/game/entity/player.cpp
  src/game/entity/player.h
  src/game/entity/player_attribute.h
  src/game/entity/player_state.cpp
  src/game/entity/player_state.h
  src/game/entity/decorator/decorator.h
  src/game/entity/decorator/lamp.cpp
  src/game/entity/decorator/lamp.h
  src/game/entity/decorator/wire.cpp
  src/game/entity/decorator/wire.h
  src/game/entity/obstacle/obstacle.h
  src/game/entity/obstacle/snow_wall.cpp
  src/game/entity/obstacle/snow_wall.h

  src/game/event/player_wall_slide.h
  src/game/event/player_dash.h
  src/game/event/player_dash_particle.h
  src/game/event/player_jump.h
  src/game/event/player_duck.h
  src/game/event/player_footstep.h
  src/game/event/snow_wall_fall.h
  src/game/event/snow_wall_land.h

  src/game/listener/particle_listener.cpp
  src/game/listener/particle_listener.h
  src/game/listener/sound_listener.cpp
  src/game/listener/sound_listener.h

  src/game/render/depth.h
  src/game/render/mountain_camera.cpp
  src/game/render/mountain_camera.h

  src/game/particle/particle_type.h
  src/game/particle/particle_presets.cpp
  src/game/particle/particle_presets.h
  src/game/particle/sprite_particle.cpp
  src/game/particle/sprite_particle.h

  src/game/asset/autotiler.cpp
  src/game/asset/autotiler.h
  src/game/asset/level_asset.cpp
  src/game/asset/level_asset.h
  src/game/asset/map_asset.cpp
  src/game/asset/map_asset.h
  src/game/asset/player_animation.cpp
  src/game/asset/player_animation.h
  src/game/asset/texture_atlas.cpp
  src/game/asset/texture_atlas.h

  src/game/map/level.cpp
  src/game/map/level.h
  src/game/map/map.cpp
  src/game/map/map.h
  src/game/map/surface.cpp
  src/game/map/surface.h

  src/game/scene/backdrop_painter.cpp
  src/game/scene/backdrop_painter.h
  src/game/scene/level_painter.cpp
  src/game/scene/level_painter.h
  src/game/scene/level_transition.cpp
  src/game/scene/level_transition.h
  src/game/scene/particle_canvas_item.cpp
  src/game/scene/particle_canvas_item.h
  src/game/scene/scene.cpp
  src/game/scene/scene.h
  src/game/scene/title/logo_screen.cpp
  src/game/scene/title/logo_screen.h
  src/game/scene/title/menu_screen.cpp
  src/game/scene/title/menu_screen.h
  src/game/scene/title/title_backdrop.cpp
  src/game/scene/title/title_backdrop.h
  src/game/scene/title/title_scene.cpp
  src/game/scene/title/title_scene.h
)

target_compile_definitions(Celeste-like PRIVATE
  CELESTE_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

target_link_libraries(Celeste-like PRIVATE
  engine
  nlohmann_json::nlohmann_json
)

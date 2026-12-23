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
  src/engine/core/frame_info.h
  src/engine/core/easing.cpp
  src/engine/core/easing.h
  src/engine/core/tween.h
  src/engine/core/transform.h
  src/engine/core/transform.cpp
  src/engine/core/camera3d.h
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
  src/engine/event/event_manager.h

  src/engine/service/service.h
  src/engine/service/service_host.cpp
  src/engine/service/service_host.h

  src/engine/render/shader.cpp
  src/engine/render/shader.h
  src/engine/rhi/types.h
  src/engine/rhi/command_list.h
  src/engine/rhi/device.h
  src/engine/rhi/opengl/opengl_device.h
  src/engine/rhi/opengl/opengl_device.cpp
  src/engine/rhi/opengl/opengl_command_list.h
  src/engine/rhi/opengl/opengl_command_list.cpp
  src/engine/render/color.h
  src/engine/render/vertex2d.h
  src/engine/render/renderer2d.cpp
  src/engine/render/renderer2d.h
  src/engine/render/renderer3d.cpp
  src/engine/render/renderer3d.h
  src/engine/render/camera_effect.cpp
  src/engine/render/camera_effect.h
  src/engine/render/camera_shake.cpp
  src/engine/render/camera_shake.h
  src/engine/render/render_service.cpp
  src/engine/render/render_resource_id.h
  src/engine/render/render_constants.h
  src/engine/render/render_resource_types.h
  src/engine/render/render_resource_api.h
  src/engine/render/canvas_display_list.h
  src/engine/render/render_frame.h
  src/engine/render/render_layer.h
  src/engine/render/screen_distortion_pass.cpp
  src/engine/render/screen_distortion_pass.h
  src/engine/render/layer_composite_pass.cpp
  src/engine/render/layer_composite_pass.h
  src/engine/render/canvas_space.cpp
  src/engine/render/canvas_space.h
  src/engine/render/render_world.cpp
  src/engine/render/render_world.h
  src/engine/render/canvas_layer.h
  src/engine/render/canvas_extractor.cpp
  src/engine/render/canvas_extractor.h
  src/engine/render/render_graph.cpp
  src/engine/render/render_graph.h
  src/engine/render/render_extension.h
  src/engine/render/render_resources.h
  src/engine/render/render_feature.h
  src/engine/render/render_pipeline.h
  src/engine/render/view_raster.cpp
  src/engine/render/view_raster.h
  src/engine/render/view_renderer.cpp
  src/engine/render/view_renderer.h
  src/engine/render/fullscreen_effect.cpp
  src/engine/render/fullscreen_effect.h
  src/engine/render/fullscreen_effect_runner.cpp
  src/engine/render/fullscreen_effect_runner.h
  src/engine/render/importer/json_fullscreen_effect_importer.cpp
  src/engine/render/importer/json_fullscreen_effect_importer.h
  src/engine/render/render_target_pool.cpp
  src/engine/render/render_target_pool.h
  src/engine/render/render_resource_manager.cpp
  src/engine/render/render_resource_manager.h
  src/engine/render/render_command.h
  src/engine/render/render_core.cpp
  src/engine/render/render_core.h
  src/engine/render/render_thread.cpp
  src/engine/render/render_thread.h
  src/engine/render/frame_renderer.cpp
  src/engine/render/frame_renderer.h
  src/engine/render/default_pipeline.cpp
  src/engine/render/default_pipeline.h
  src/engine/render/default_view_renderer.cpp
  src/engine/render/default_view_renderer.h
  src/engine/render/render_service.h
    src/engine/render/canvas2d.cpp
  src/engine/render/canvas2d.h
  src/engine/render/canvas_item.cpp
  src/engine/render/canvas_item.h
  src/engine/render/render_target.cpp
  src/engine/render/render_target.h
  src/engine/render/render_view.h
  src/engine/render/render_state.h
                src/engine/render/viewport.cpp
  src/engine/render/viewport.h
      src/engine/render/blend_mode.h
      src/engine/render/composite_pass.cpp
  src/engine/render/composite_pass.h
  src/engine/render/post_process.h
  src/engine/render/blur_pass.cpp
  src/engine/render/blur_pass.h
  src/engine/render/lighting.cpp
  src/engine/render/lighting.h
  src/engine/render/mesh.cpp
  src/engine/render/mesh.h
  src/engine/render/mesh_data.h
  src/engine/render/material.cpp
  src/engine/render/material.h
  src/engine/render/material_desc.h
  src/engine/render/canvas_material.cpp
  src/engine/render/canvas_material.h
  src/engine/render/mesh_instance.cpp
  src/engine/render/mesh_instance.h
  src/engine/render/texture.cpp
  src/engine/render/texture.h
  src/engine/render/bitmap_font.cpp
  src/engine/render/bitmap_font.h
  src/engine/render/importer/json_bitmap_font_importer.cpp
  src/engine/render/importer/json_bitmap_font_importer.h
  src/engine/render/importer/json_material_importer.cpp
  src/engine/render/importer/json_material_importer.h
  src/engine/render/importer/json_canvas_material_importer.cpp
  src/engine/render/importer/json_canvas_material_importer.h
  src/engine/render/importer/obj_mesh_importer.cpp
  src/engine/render/importer/obj_mesh_importer.h
  src/engine/render/importer/png_texture_importer.cpp
  src/engine/render/importer/png_texture_importer.h

  src/engine/effect/screen_effect.h
  src/engine/effect/screen_effects.cpp
  src/engine/effect/screen_effects.h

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
  src/engine/physics/listeners.cpp
  src/engine/physics/collision_interaction.h
  src/engine/physics/contact_modifier.h
  src/engine/physics/world2d.cpp
  src/engine/physics/world2d.h
  src/engine/physics/world3d.cpp
  src/engine/physics/world3d.h

  src/engine/particle/particle.h
  src/engine/particle/particle_manager.cpp
  src/engine/particle/particle_manager.h

  src/engine/asset/asset.cpp
  src/engine/asset/asset.h
  src/engine/asset/asset_importer.h
  src/engine/asset/asset_scope.h

  src/engine/audio/audio_backend.h
  src/engine/audio/audio_buffer.h
  src/engine/audio/audio_clip.cpp
  src/engine/audio/audio_clip.h
  src/engine/audio/audio_decoder.h
  src/engine/audio/importer/file_audio_clip_importer.cpp
  src/engine/audio/importer/file_audio_clip_importer.h
  src/engine/audio/audio_manager.cpp
  src/engine/audio/audio_manager.h
  src/engine/audio/audio_mixer.cpp
  src/engine/audio/audio_mixer.h
  src/engine/audio/audio_output.h
  src/engine/audio/audio_source.h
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
  src/engine/entity/entity.cpp
  src/engine/entity/entity.h
  src/engine/entity/entity_tracker.h
  src/engine/entity/entity2d.cpp
  src/engine/entity/entity2d.h
  src/engine/entity/entity3d.cpp
  src/engine/entity/entity3d.h
  src/engine/entity/physics_entity.cpp
  src/engine/entity/physics_entity.h
  src/engine/entity/state.h

  src/engine/input/action.h
  src/engine/input/key_code.h
  src/engine/input/input_context.h
  src/engine/input/input_router.cpp
  src/engine/input/input_router.h
  src/engine/input/mapping.cpp
  src/engine/input/mapping.h

  src/engine/scene/scene.cpp
  src/engine/scene/scene.h
  src/engine/scene/scene_context.h
  src/engine/scene/scene_layer.h
  src/engine/scene/scene_layer_context.h
  src/engine/scene/scene_layer_stack.cpp
  src/engine/scene/scene_layer_stack.h
  src/engine/scene/scene_manager.cpp
  src/engine/scene/scene_manager.h

  src/engine/script/task.h
  src/engine/script/task_runner.cpp
  src/engine/script/task_runner.h
  src/engine/script/script.h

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
  src/game/physics/one_way_platform_interaction.cpp
  src/game/physics/one_way_platform_interaction.h

  src/game/save/save_codec.cpp
  src/game/save/save_codec.h
  src/game/save/save_data.h
  src/game/save/save.cpp
  src/game/save/save.h
  src/game/save/save_manager.cpp
  src/game/save/save_manager.h
  src/game/save/save_progress.cpp
  src/game/save/save_progress.h
  src/game/save/save_store.cpp
  src/game/save/save_store.h

  src/game/session/progress_tracker.cpp
  src/game/session/progress_tracker.h
  src/game/session/level_state_restorer.cpp
  src/game/session/level_state_restorer.h

  src/game/entity/player.cpp
  src/game/entity/player.h
  src/game/entity/player_attribute.h
  src/game/entity/player_snapshot.h
  src/game/entity/player_state.cpp
  src/game/entity/player_state.h
  src/game/entity/checkpoint.cpp
  src/game/entity/checkpoint.h
  src/game/entity/restorable_entity.h
  src/game/entity/bird_npc.cpp
  src/game/entity/bird_npc.h
  src/game/entity/bridge/bridge.cpp
  src/game/entity/bridge/bridge.h
  src/game/entity/bridge/bridge_tile.cpp
  src/game/entity/bridge/bridge_tile.h
  src/game/entity/decorator/decorator.h
  src/game/entity/decorator/flutter_bird.cpp
  src/game/entity/decorator/flutter_bird.h
  src/game/entity/decorator/lamp.cpp
  src/game/entity/decorator/lamp.h
  src/game/entity/decorator/bonfire.cpp
  src/game/entity/decorator/bonfire.h
  src/game/entity/decorator/light_beam.cpp
  src/game/entity/decorator/light_beam.h
  src/game/entity/decorator/forsaken_city_satellite.cpp
  src/game/entity/decorator/forsaken_city_satellite.h
  src/game/entity/decorator/memorial.cpp
  src/game/entity/decorator/memorial.h
  src/game/entity/decorator/overlay_wall.cpp
  src/game/entity/decorator/overlay_wall.h
  src/game/entity/decorator/pavement.cpp
  src/game/entity/decorator/pavement.h
  src/game/entity/decorator/wire.cpp
  src/game/entity/decorator/wire.h
  src/game/entity/obstacle/obstacle.h
  src/game/entity/obstacle/jump_thru.cpp
  src/game/entity/obstacle/jump_thru.h
  src/game/entity/obstacle/crumble_block.cpp
  src/game/entity/obstacle/crumble_block.h
  src/game/entity/obstacle/cassette_block.cpp
  src/game/entity/obstacle/cassette_block.h
  src/game/entity/obstacle/cassette_block_manager.cpp
  src/game/entity/obstacle/cassette_block_manager.h
  src/game/entity/obstacle/dash_block.cpp
  src/game/entity/obstacle/dash_block.h
  src/game/entity/obstacle/falling_block.cpp
  src/game/entity/obstacle/falling_block.h
  src/game/entity/obstacle/platform.h
  src/game/entity/obstacle/refill.cpp
  src/game/entity/obstacle/refill.h
  src/game/entity/obstacle/snow_wall.cpp
  src/game/entity/obstacle/snow_wall.h
  src/game/entity/obstacle/solid_block.cpp
  src/game/entity/obstacle/solid_block.h
  src/game/entity/obstacle/spikes.cpp
  src/game/entity/obstacle/spikes.h
  src/game/entity/obstacle/spring.cpp
  src/game/entity/obstacle/spring.h
  src/game/entity/obstacle/zip_mover.cpp
  src/game/entity/obstacle/zip_mover.h
  src/game/entity/npc00_granny.cpp
  src/game/entity/npc00_granny.h
  src/game/entity/npc00_granny_state.cpp
  src/game/entity/npc00_granny_state.h
  src/game/entity/vehicle/car.cpp
  src/game/entity/vehicle/car.h
  src/game/entity/collectible/strawberry.cpp
  src/game/entity/collectible/strawberry.h
  src/game/entity/collectible/strawberry_trail.cpp
  src/game/entity/collectible/strawberry_trail.h
  src/game/entity/collectible/cassette.cpp
  src/game/entity/collectible/cassette.h
  src/game/entity/collectible/heart_gem.cpp
  src/game/entity/collectible/heart_gem.h
  src/game/entity/npc01_theo.cpp
  src/game/entity/npc01_theo.h

  src/game/event/player_wall_slide.h
  src/game/event/player_dash.h
  src/game/event/player_dash_particle.h
  src/game/event/strawberry_wings_burst.h
  src/game/event/strawberry_pulse.h
  src/game/event/refill_particle.h
  src/game/event/player_jump.h
  src/game/event/player_duck.h
  src/game/event/player_footstep.h
  src/game/event/player_dead.h
  src/game/event/player_respawn.h
  src/game/event/snow_wall_fall.h
  src/game/event/snow_wall_land.h
  src/game/event/snow_wall_shake.h
  src/game/event/bridge_collapse.h
  src/game/event/bridge_collapse_end.h
  src/game/event/bridge_support_break.h
  src/game/event/crumble_block_dust.h
  src/game/event/entity_land.h
  src/game/event/granny_laugh.h
  src/game/event/checkpoint_activated.h
  src/game/event/granny_talk_requested.h
  src/game/event/set_session_flag_requested.h
  src/game/event/bird_ending_requested.h
  src/game/event/room_activated.h
  src/game/event/room_transition.h

  src/game/listener/particle_listener.cpp
  src/game/listener/particle_listener.h
  src/game/listener/player_dash_trail_listener.cpp
  src/game/listener/player_dash_trail_listener.h
  src/game/listener/player_dash_screen_listener.cpp
  src/game/listener/player_dash_screen_listener.h
  src/game/listener/strawberry_pulse_listener.cpp
  src/game/listener/strawberry_pulse_listener.h
  src/game/listener/player_death_effect_listener.cpp
  src/game/listener/player_death_effect_listener.h
  src/game/listener/player_death_transition_listener.cpp
  src/game/listener/player_death_transition_listener.h
  src/game/listener/player_transition_listener.cpp
  src/game/listener/player_transition_listener.h
  src/game/listener/sound_listener.cpp
  src/game/listener/sound_listener.h

  src/game/audio/audio_director.cpp
  src/game/audio/audio_director.h
  src/game/audio/audio_tracks.h
  src/game/audio/master_output.cpp
  src/game/audio/master_output.h
  src/game/audio/sfx.cpp
  src/game/audio/sfx.h

  src/game/render/camera_zoom.cpp
  src/game/render/camera_zoom.h
  src/game/render/game_renderers.h
  src/game/render/lighting/bloom_source.h
  src/game/render/lighting/lighting_feature.cpp
  src/game/render/lighting/lighting_feature.h
  src/game/render/lighting/light_source.h
  src/game/render/lighting/lighting_data.h
  src/game/render/render_layer.h
  src/game/render/depth.h
  src/game/render/mountain_backdrop.cpp
  src/game/render/mountain_backdrop.h
  src/game/render/level_painter.cpp
  src/game/render/level_painter.h

  src/game/particle/particle_type.h
  src/game/particle/particle_presets.cpp
  src/game/particle/particle_presets.h
  src/game/particle/sprite_particle.cpp
  src/game/particle/sprite_particle.h

  src/game/asset/autotiler.cpp
  src/game/asset/autotiler.h
  src/game/asset/importer/binary_map_importer.cpp
  src/game/asset/importer/binary_map_importer.h
  src/game/asset/importer/json_dialogue_importer.cpp
  src/game/asset/importer/json_dialogue_importer.h
  src/game/asset/importer/json_portrait_importer.cpp
  src/game/asset/importer/json_portrait_importer.h
  src/game/asset/importer/json_textbox_importer.cpp
  src/game/asset/importer/json_textbox_importer.h
  src/game/asset/importer/json_animation_importer.cpp
  src/game/asset/importer/json_animation_importer.h
  src/game/asset/importer/json_texture_atlas_importer.cpp
  src/game/asset/importer/json_texture_atlas_importer.h
  src/game/asset/level_asset.cpp
  src/game/asset/level_asset.h
  src/game/asset/map_asset.cpp
  src/game/asset/map_asset.h
  src/game/asset/animation.cpp
  src/game/asset/animation.h
  src/game/asset/dialogue_asset.h
  src/game/asset/portrait_asset.h
  src/game/asset/textbox_asset.h
  src/game/asset/player_frame.h
  src/game/asset/texture_atlas.cpp
  src/game/asset/texture_atlas.h

  src/game/dialogue/dialogue.cpp
  src/game/dialogue/dialogue.h
  src/game/dialogue/dialogue_layer.cpp
  src/game/dialogue/dialogue_layer.h
  src/game/dialogue/portrait_player.cpp
  src/game/dialogue/portrait_player.h

  src/game/cutscene/bird_tutorial_layer.cpp
  src/game/cutscene/bird_tutorial_layer.h
  src/game/cutscene/cs00_ending.cpp
  src/game/cutscene/cs00_ending.h
  src/game/cutscene/cs01_ending.cpp
  src/game/cutscene/cs01_ending.h
  src/game/cutscene/cs00_granny.cpp
  src/game/cutscene/cs00_granny.h
  src/game/cutscene/cutscene_director.cpp
  src/game/cutscene/cutscene_director.h
  src/game/cutscene/cutscene_runner.cpp
  src/game/cutscene/cutscene_runner.h
  src/game/cutscene/prologue_ending_layer.cpp
  src/game/cutscene/prologue_ending_layer.h

  src/game/map/level.cpp
  src/game/map/level.h
  src/game/map/level_loader.cpp
  src/game/map/level_loader.h
  src/game/map/map_layout.cpp
  src/game/map/map_layout.h
  src/game/map/map_service.cpp
  src/game/map/map_service.h
  src/game/map/room.cpp
  src/game/map/room.h
  src/game/map/surface.cpp
  src/game/map/surface.h
  src/game/map/trigger.cpp
  src/game/map/trigger.h

  src/game/effect/hires_snow.cpp
  src/game/effect/hires_snow.h
  src/game/effect/backdrop_context.h
  src/game/effect/snow_backdrop.cpp
  src/game/effect/snow_backdrop.h
  src/game/effect/snowfall.cpp
  src/game/effect/snowfall.h
  src/game/effect/title_overlay.cpp
  src/game/effect/title_overlay.h
  src/game/effect/granny_hahaha.cpp
  src/game/effect/granny_hahaha.h
  src/game/effect/curtain_effect.cpp
  src/game/effect/curtain_effect.h
  src/game/effect/player_death_effect.cpp
  src/game/effect/player_death_effect.h
  src/game/effect/player_dash_trail.cpp
  src/game/effect/player_dash_trail.h
  src/game/effect/player_dash_wave.cpp
  src/game/effect/player_dash_wave.h
  src/game/effect/displacement_bursts.cpp
  src/game/effect/displacement_bursts.h
  src/game/effect/screen_fade.cpp
  src/game/effect/screen_fade.h

  src/game/ui/menu.cpp
  src/game/ui/menu.h

  src/game/scene/backdrop_painter.cpp
  src/game/scene/backdrop_painter.h
  src/game/scene/particle_canvas_item.cpp
  src/game/scene/particle_canvas_item.h
  src/game/scene/pause_menu_layer.cpp
  src/game/scene/pause_menu_layer.h
  src/game/scene/scene.cpp
  src/game/scene/scene.h
  src/game/scene/ui_config.h
  src/game/scene/ui_draw.h
  src/game/scene/intro/intro_vignette_scene.cpp
  src/game/scene/intro/intro_vignette_scene.h
  src/game/scene/title/assist_mode_panel.cpp
  src/game/scene/title/assist_mode_panel.h
  src/game/scene/title/logo_layer.cpp
  src/game/scene/title/logo_layer.h
  src/game/scene/title/file_select_layer.cpp
  src/game/scene/title/file_select_layer.h
  src/game/scene/title/menu_layer.cpp
  src/game/scene/title/menu_layer.h
  src/game/scene/title/name_entry_panel.cpp
  src/game/scene/title/name_entry_panel.h

  src/game/overworld/chapter_catalog.cpp
  src/game/overworld/chapter_catalog.h
  src/game/overworld/chapter_select_layer.cpp
  src/game/overworld/chapter_select_layer.h
  src/game/overworld/overworld_scene.cpp
  src/game/overworld/overworld_scene.h
)

target_compile_definitions(Celeste-like PRIVATE
  CELESTE_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

target_link_libraries(Celeste-like PRIVATE
  engine
  nlohmann_json::nlohmann_json
  stb::stb
)

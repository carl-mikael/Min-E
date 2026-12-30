#include "game1.h"

#include "assetManager.h"
#include "core/sceneFace.h"
#include "glm/ext/matrix_float4x4.hpp"
#include "input/gInput.h"
#include "macros.h"
#include "minE.h"
#include "platform/platform.h"
#include "renderer/new_rend.h"
#include "renderer/renderer.h"
#include "util/util.h"

#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "glm/trigonometric.hpp"
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <glm/glm.hpp>
#include <iterator>
#include <string>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <windows.h>

using logic_update_func = void (*)(MinE::engine_state_ *state) noexcept;

namespace
{

logic_update_func hf_logic_update;
HMODULE h_game_logic_dll = nullptr;

void free_game_logic_dll() noexcept
{
	if (h_game_logic_dll != nullptr)
	{
		FreeLibrary(h_game_logic_dll);
		h_game_logic_dll = nullptr;
	}
}

bool reload_logic_dll() noexcept
{
	free_game_logic_dll();

	constexpr const char temp_dll_path[] = "runtime/"
										   "game_logic_temp.dll";
	constexpr const char game_logic_dll_path[] =
		"deps/" STR_DEF(GAME_LOGIC_DLL_NAME) ".dll";

	std::error_code ec;
	std::filesystem::copy_file(
		game_logic_dll_path, temp_dll_path,
		std::filesystem::copy_options::overwrite_existing, ec);

	if (ec.value() != 0)
	{
		LOG("ERROR trying to copy file: " << game_logic_dll_path
		                                  << " to: " << temp_dll_path);
		return false;
	}

	h_game_logic_dll = LoadLibraryA(temp_dll_path);
	return true;
}

void reload_logic_functions() noexcept
{
	hf_logic_update =
		(logic_update_func)GetProcAddress(h_game_logic_dll, "logic_update");
}

} // namespace

void game1::preloop(MinE::engine_state_ *state) noexcept
{
	game1::game_state_ &game_state = m_gs(state);

	m_gs(state).no_record = input::get_new_owner();

#pragma region gpu_driven_start
	const char *models[]{
		"asset/model/cube.obj",
		"asset/model/cube.obj",
		// "asset/model/tree.obj",
	    // "asset/model/stacked_cubes.obj",
		"asset/model/t_shape.obj",
		// "asset/model/StoneGolem.obj",
	};
	core::upload_models_from_disk(state, models, std::size(models));

	am::mesh_handle_ initial_mesh_handle =
		state->am_state.mesh_handles[state->am_state.model_handles[0]
	                                     .first_mesh_handle_idx];
	am::mesh_handle_ goal_mesh_handle =
		state->am_state.mesh_handles[state->am_state.model_handles[2]
	                                     .first_mesh_handle_idx];
	renderer::mesh_storage_ goal_mesh{};
	renderer::create_mesh_copy(state->rend_state.base_attributes,
	                           goal_mesh_handle.base_vertex,
	                           goal_mesh_handle.vertex_count, goal_mesh);
	renderer::bind_to_ssbo(goal_mesh);
	game_state.effect_vertices = goal_mesh.vertex_count;
	game_state.effect_base_vertex = goal_mesh.base_vertex;

	const char *textures[]{
		"asset/model/plank.jpg",
		"asset/model/bamboo.jpg",
		"asset/model/panel.jpg",
	};
	core::upload_textures(state, textures, std::size(textures));

	struct objects_
	{
		std::vector<glm::mat4> transforms{};
		std::vector<uint32_t> model_indices{};
	} objects;
	constexpr uint32_t object_count = std::size(models);
	objects.transforms = std::vector<glm::mat4>(object_count);
	objects.model_indices = std::vector<uint32_t>(object_count);

	for (uint32_t i{0}; i < object_count; ++i)
	{
		objects.transforms[i] =
			glm::translate(glm::mat4{1}, glm::vec3{6.0f * (float)i - 12.0f,
		                                           (float)i * 3.0f, 0.0f});

		objects.model_indices[i] = i;
	}

	// use objects to create instances, which are meshes

	struct instances_
	{
		std::vector<uint32_t> texture_map{};
		std::vector<uint32_t> transform_map{};
		std::vector<uint32_t> mesh_map{};
	} instances{};

	std::vector<rend::draw_command_> draw_commands{};
	// Because each mesh and aabb is one-to-one, as in I use the same map for
	// both, instead of having aabbMap & meshMap. Which means that if I want an
	// aabb, I need a mesh for that idx as well. Which is why I add both an
	// empty draw command (aka mesh), and an bounding box that's always being
	// culled.
	draw_commands.push_back({});
	state->am_state.bounding_boxes.insert(
		state->am_state.bounding_boxes.begin(),
		cuboid_{vec3_{}, vec3_{-9999999, -9999999, -9999999}});
	instances.texture_map.push_back({0});
	instances.transform_map.push_back({0});
	instances.mesh_map.push_back({0});

	uint32_t mesh_count{1};
	for (uint32_t model_idx{0}; model_idx < object_count; ++model_idx)
	{
		const auto &model_handle = state->am_state.model_handles[model_idx];

		// Local mesh idx as in that model's mesh idx
		for (uint32_t local_mesh_idx{0};
		     local_mesh_idx < model_handle.mesh_count; ++local_mesh_idx)
		{
			// Draw command
			const auto &mesh_handle =
				state->am_state
					.mesh_handles[model_handle.first_mesh_handle_idx +
			                      local_mesh_idx];
			rend::draw_command_ draw_command{mesh_handle.index_count, 0,
			                                 mesh_handle.first_index,
			                                 mesh_handle.base_vertex, 0};

			draw_commands.push_back(draw_command);

			// Model idx and mesh_count are placeholder values

			// Texture
			instances.texture_map.push_back(model_idx);

			// Transform map
			instances.transform_map.push_back(model_idx);

			// Mesh map
			instances.mesh_map.push_back(mesh_count);
			++mesh_count;
		}
	}

	// Force hide first two meshes
	// instances.mesh_map[1] = 0;
	// instances.mesh_map[2] = 0;

	rend::world_ &storages = game_state.storages;
	const uint32_t nr_of_unique_meshes = mesh_count;
	game_state.nr_of_unique_meshes = nr_of_unique_meshes;
	const uint32_t nr_of_meshes = mesh_count;
	game_state.nr_of_mesh_instances = nr_of_meshes;
	const uint32_t nr_of_models_in_the_world = std::size(models);
	rend::allocate_texture_map_storage(nr_of_meshes, storages.texture_map);
	rend::set_texture_map_data(storages.texture_map,
	                           instances.texture_map.data());
	rend::bind_texture_map(storages.texture_map);

	rend::create_transform_map_storage(
		nr_of_meshes, instances.transform_map.data(), storages.transform_map);
	rend::bind_transform_map(storages.transform_map);

	rend::allocate_mesh_map_storage(nr_of_meshes, storages.mesh_map);
	rend::set_mesh_map_data(storages.mesh_map, instances.mesh_map.data());
	rend::bind_mesh_map(storages.mesh_map);

	rend::allocate_draw_map_storage(nr_of_meshes, storages.draw_map);
	rend::bind_draw_map(storages.draw_map);

	rend::create_bounding_box_storage(nr_of_unique_meshes,
	                                  state->am_state.bounding_boxes.data(),
	                                  storages.bounding_boxes);
	rend::bind_bounding_box_storage(storages.bounding_boxes);

	rend::create_draw_command_storage(nr_of_unique_meshes, draw_commands.data(),
	                                  storages.draw_commands);
	rend::bind_draw_commands_to_indirect(storages.draw_commands);
	rend::bind_draw_commands_to_ssbo(storages.draw_commands);

	rend::allocate_transform_storage(nr_of_models_in_the_world,
	                                 storages.transforms);
	rend::set_transform_data(storages.transforms,
	                         glm::value_ptr(objects.transforms.front()));
	rend::bind_transform_storage(storages.transforms);

	rend::storage_ debug_storage{};
	rend::create_and_bind_debug_storage(200, debug_storage);

	std::string glsl_semantics{};
	util::read_file("../engine/src/" GLSL_SEMANTICS_STR, glsl_semantics);

	renderer::create_comp_shader(glsl_semantics.c_str(),
	                             "asset/shader/reset_draw.comp",
	                             game_state.reset_comp_prog);

	renderer::create_comp_shader(glsl_semantics.c_str(),
	                             "asset/shader/cull.comp",
	                             game_state.cull_comp_prog);

	renderer::create_comp_shader(glsl_semantics.c_str(),
	                             "asset/shader/effect.comp",
	                             game_state.effect_comp_prog);
	game_state.tot_effect_time = 0.5f;
	game_state.current_effect_time = 0.0f;

	// --
	// renderer::use_shader(game_state.effect_comp_prog);
	// renderer::set_uint_uniform(game_state.effect_comp_prog, "base_vertex",
	//                            game_state.effect_base_vertex);

	// // double dt = platform::delta_time(state->pf_state.timer);
	// // game_state.current_effect_time += dt;
	// // float remaining_time =
	// // 	game_state.tot_effect_time - game_state.current_effect_time;
	// // float t = dt / remaining_time;
	// renderer::set_float_uniform(game_state.effect_comp_prog, "t", 1.0f);
	// renderer::dispatch_comp(game_state.effect_vertices, 1, 1);
	// --

	renderer::shader_program merge_prog{};
	renderer::create_comp_shader(glsl_semantics.c_str(),
	                             "asset/shader/merge.comp", merge_prog);

	renderer::set_uint_uniform(merge_prog, "initial_base_vertex",
	                           initial_mesh_handle.base_vertex);
	renderer::set_uint_uniform(merge_prog, "initial_transform_idx1", 0u);
	renderer::set_uint_uniform(merge_prog, "initial_transform_idx2", 1u);

	renderer::set_uint_uniform(merge_prog, "goal_base_vertex",
	                           goal_mesh_handle.base_vertex);
	renderer::set_uint_uniform(merge_prog, "goal_transform_idx", 2u);

	renderer::use_shader(merge_prog);
	renderer::dispatch_comp(goal_mesh.vertex_count / 2, 2, 1);
	renderer::use_shader(state->rend_state.shader_data.program);

	// This will unbind the normal shader prog.....
	// renderer::use_shader(comp_prog);
	// renderer::dispatch_comp(nr_of_unique_meshes, 1, 1);

	// renderer::use_shader(state->rend_state.shader_data.program);

#pragma endregion

	game_state.player1 = game1::player_{input::get_new_owner(), glm::mat4{1},
	                                    glm::vec2{0}, 20.0f, 1.0f};

	constexpr float near_plane{0.1f}, far_plane{100.0f};
	constexpr float fov{glm::radians(45.0f)};

	glm::mat4 perspective = glm::perspective(
		fov, platform::get_aspect(state->pf_state.window, false), near_plane,
		far_plane);
	game_state.camera = renderer::create_matrix_ubo();

	renderer::upload_projection(game_state.camera, glm::value_ptr(perspective));

	glm::mat4 view = glm::lookAt(glm::vec3{0, 5, 30}, glm::vec3{0, 5, 0},
	                             glm::vec3{0, 1, 0});

	renderer::upload_view(game_state.camera, glm::value_ptr(view));

	platform::set_cursor_mode(state->pf_state.window,
	                          platform::cursor_mode::Hidden);

	game_state.player1.inp_handle = input::get_new_owner();
	game1::bind_inputs(game_state.player1.inp_handle, game_state.no_record);

	platform::set_cursor_pos(state->pf_state.window,
	                         (double)state->pf_state.window.width / 2,
	                         (double)state->pf_state.window.height / 2);

	// renderer::command_view_ commands_view{
	// 	reinterpret_cast<renderer::draw_command_ *>(
	// 		scene.entities.mesh_storage.components.buffer),
	// 	scene.entities.mesh_storage.components.base};
	// renderer::set_draw_commands(commands_view, scene.rend_data.commands);

	// renderer::set_texture_map_data(
	// 	scene.rend_data.tex_map, scene.entities.texture_storage.components.base,
	// 	reinterpret_cast<uint32_t *>(
	// 		scene.entities.texture_storage.components.buffer));

	core::save_state(state);
}

void game1::update(MinE::engine_state_ *state) noexcept
{
	game1::game_state_ &game_state = m_gs(state);
	platform::get_cursor_pos(state->pf_state.window, game_state.mouse_pos.x,
	                         game_state.mouse_pos.y);

	input::dirty_actions_t dirty_actions{};
	switch (game_state.input->current_state)
	{

	case game_state_::input_::e_state::Playing:
	{
		dirty_actions = input::get_dirty_actions(game_state.player1.inp_handle);
	}
	break;

	case game_state_::input_::e_state::Recording:
	{
		dirty_actions = input::get_dirty_actions(game_state.player1.inp_handle);
		game_state.input->recording.inputs.push_back(dirty_actions);

		double mouse_dx, mouse_dy;

		platform::get_cursor_delta(mouse_dx, mouse_dy);
		game_state.input->recording.mouse_deltas.push_back(
			vec2d{mouse_dx, mouse_dy});

		++game_state.input->recording.nr_of_frames;
	}
	break;

	case game_state_::input_::e_state::Playback:
	{
		if (game_state.input->recording.current_frame ==
		    game_state.input->recording.nr_of_frames)
		{
			LOG("No more inputs to play back, setting state to playing");
			game_state.input->current_state =
				game_state_::input_::e_state::Playing;
			break;
		}

		dirty_actions = game_state.input->recording
		                    .inputs[game_state.input->recording.current_frame];
		const auto mouse_delta =
			game_state.input->recording
				.mouse_deltas[game_state.input->recording.current_frame];
		game_state.mouse_pos += mouse_delta;
		platform::set_cursor_pos(state->pf_state.window, game_state.mouse_pos.x,
		                         game_state.mouse_pos.y);

		++game_state.input->recording.current_frame;
	}
	break;

	default:
	{
		LOG("Inp state not handled: "
		    << (uint8_t)game_state.input->current_state);
	}
	break;
	}

	for (auto &action_data : dirty_actions)
	{
		switch (action_data.action)
		{
		case (input::state_idx)game1::input_state::YAxis:
		{
			game_state.player1.movement_inp.y = action_data.value;
		}
		break;

		case (input::state_idx)game1::input_state::XAxis:
		{
			game_state.player1.movement_inp.x = action_data.value;
		}
		break;

		default:
		{
			LOG("Implementation for player input is missing for: "
			    << action_data.action);
		}
		break;
		}
	}

	input::dirty_actions_t no_record_actions =
		input::get_dirty_actions(game_state.no_record);
	for (auto &action_data : no_record_actions)
	{
		switch (action_data.action)
		{

		case (input::state_idx)game1::input_state::Exit:
		{
			platform::qclose(state->pf_state.window);
		}
		break;

		case (input::state_idx)game1::input_state::ToggleRecord:
		{
			// Start recording
			if (game_state.input->current_state ==
			    game_state_::input_::e_state::Playing)
			{
				LOG("Started recording!");
				core::save_state(state);
				// Reset state
				game_state.input->recording.inputs.clear();
				game_state.input->recording.mouse_deltas.clear();
				game_state.input->recording.current_frame = 0;
				game_state.input->recording.nr_of_frames = 0;
				// Change rec state
				game_state.input->current_state =
					game_state_::input_::e_state::Recording;
			}
			// Stop recording
			else if (game_state.input->current_state ==
			         game_state_::input_::e_state::Recording)
			{
				LOG("Stopped recording!");
				game_state.input->current_state =
					game_state_::input_::e_state::Playing;
			}
			else
			{
				LOG("I'm not handling toggling record during playback");
			}
		}
		break;

		case (input::state_idx)game1::input_state::TogglePlayback:
		{
			// Start playback
			if (game_state.input->current_state ==
			    game_state_::input_::e_state::Playing)
			{
				LOG("Starting playback!");
				core::use_saved_state(state);
				// Start recordin from first recorded frame
				game_state.input->recording.current_frame = 0;
				// Switch state
				game_state.input->current_state =
					game_state_::input_::e_state::Playback;
			}
			// Stop playback
			else if (game_state.input->current_state ==
			         game_state_::input_::e_state::Playback)
			{
				LOG("Stopping playback");
				// Switch state
				game_state.input->current_state =
					game_state_::input_::e_state::Playing;

				game_state.player1.movement_inp = game1::vec2i{0};
			}
			else
			{
				LOG("I'm not handling playback from recording");
			}
		}
		break;

		case (input::state_idx)game1::input_state::HotReloadLogic:
		{
			LOG("Hot reloading logic!");
			reload_logic();
		}
		break;

		default:
		{
			LOG("Doesn't handle no record action: " << action_data.value);
		}
		break;
		}
	}
#pragma endregion

#pragma region handle-input
	game1::vec2d mouse_delta{};
	platform::get_cursor_delta(mouse_delta.x, mouse_delta.y);
	if (mouse_delta != game1::vec2d(0))
	{
		const game1::vec2d rotation =
			mouse_delta * (double)game_state.player1.yaw_speed *
			platform::delta_time(state->pf_state.timer) * -1.;

		game_state.player1.transform *=
			glm::rotate(glm::mat4{1}, (float)rotation.y, glm::vec3{1, 0, 0});

		glm::vec3 player1_up =
			glm::inverse(game_state.player1.transform) * glm::vec4(0, 1, 0, 0);
		game_state.player1.transform *=
			glm::rotate(glm::mat4{1}, (float)rotation.x, player1_up);
	}

	if (game_state.player1.movement_inp != glm::vec<2, int32_t>{0})
	{
		glm::vec2 normalized_inp{glm::normalize(
			glm::vec<2, float>(game_state.player1.movement_inp))};

		glm::vec3 movement = glm::vec3{normalized_inp.x, 0, normalized_inp.y};

		movement *=
			static_cast<float>(game_state.player1.movement_speed *
		                       platform::delta_time(state->pf_state.timer));
		game_state.player1.transform =
			glm::translate(game_state.player1.transform, movement);
	}
#pragma endregion

	hf_logic_update(state);
}

void game1::render(MinE::engine_state_ *state) noexcept
{
	game1::game_state_ &game_state = m_gs(state);

	renderer::use_shader(game_state.effect_comp_prog);
	renderer::set_uint_uniform(game_state.effect_comp_prog, "base_vertex",
	                           game_state.effect_base_vertex);

	if (state->pf_state.timer.tick_time > 1.0f &&
	    game_state.current_effect_time < game_state.tot_effect_time)
	{
		if (state->pf_state.timer.last_time < 1.0f)
		{
			uint32_t indices[] = {0, 0};
			rend::update_mesh_map_data(game_state.storages.mesh_map,
			                           sizeof(uint32_t), indices,
			                           sizeof(indices));
		}

		double dt = platform::delta_time(state->pf_state.timer);
		float remaining_time =
			game_state.tot_effect_time - game_state.current_effect_time;
		remaining_time = min(remaining_time, 1.0f);
		float t = dt / remaining_time;
		renderer::set_float_uniform(game_state.effect_comp_prog, "t", t);
		renderer::dispatch_comp(game_state.effect_vertices, 1, 1);
		game_state.current_effect_time += dt;
	}

	// core::scene_ scene{};
	// core::get_current_scene(state->scenes_state, scene);

	// glm::mat4 view = glm::inverse(game_state.player1.transform);
	// renderer::upload_view(game_state.camera, glm::value_ptr(view));

	// renderer::float_view model_view{
	// 	.data = reinterpret_cast<float *>(
	// 		scene.entities.transform_storage.components.buffer),
	// 	.bytes = scene.entities.transform_storage.components.base,
	// };
	// renderer::set_transforms(model_view, scene.rend_data.transforms);

	// // Moved clear color and clear in here
	// renderer::draw_scene(
	// 	state->scenes_state.scenes.data[state->scenes_state.current.index]
	// 		.rend_data);

	// This will unbind the normal shader prog.....
	renderer::use_shader(game_state.reset_comp_prog);
	renderer::dispatch_comp(game_state.nr_of_unique_meshes, 1, 1);

	renderer::use_shader(game_state.cull_comp_prog);
	renderer::dispatch_comp(game_state.nr_of_mesh_instances, 1, 1);

	renderer::use_shader(state->rend_state.shader_data.program);
	rend::draw(game_state.storages);
}

void game1::destroy(MinE::engine_state_ *) noexcept { free_game_logic_dll(); }

void *game1::create_copy_of_game_state(MinE::engine_state_ *state) noexcept
{
	LOG("Creating new game state copy");
	return new game1::game_state_{m_gs(state)};
}

void game1::destroy_game_state(MinE::engine_state_ *state) noexcept
{
	LOG("Destroying gs");
	delete &m_gs(state);
}

void game1::copy_game_state(void *dst, void *src) noexcept
{
	LOG("Copying game state");
	(*(static_cast<game1::game_state_ *>(dst))) =
		(*(static_cast<game1::game_state_ *>(src)));
}

bool game1::reload_logic() noexcept
{
	const bool success = reload_logic_dll();
	if (!success)
	{
		return false;
	}

	reload_logic_functions();
	return true;
}

void game1::run() noexcept
{
	const bool success = reload_logic();
	if (!success)
	{
		return;
	}

	MinE::game_callbacks_ game_functions{};
	game_functions.f_copy_user_state = &game1::copy_game_state;
	game_functions.f_create_new_user_state = &game1::create_copy_of_game_state;
	game_functions.f_destroy_user_state = &game1::destroy_game_state;
	game_functions.f_preloop = &game1::preloop;
	game_functions.f_update = &game1::update;
	game_functions.f_render = &game1::render;
	game_functions.f_destroy = &game1::destroy;

	game1::game_state_::input_ game_input{};
	game1::game_state_ game_state{};
	game_state.input = &game_input;
	MinE::go(&game_functions, (void *)&game_state);
}

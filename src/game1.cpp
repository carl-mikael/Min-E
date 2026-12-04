#pragma once
#include "assetManager.h"
#include "minE.h"

#include "input/new_input.h"
#include "renderer/renderer.h"
#include <cassert>
#include <iterator>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/fwd.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "glm/trigonometric.hpp"
#include "macros.h"
#include "util/util.h"
#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <glm/glm.hpp>

namespace game1
{

struct renderer_handles
{
	renderer::handle_ handle;
	renderer::model_matrices_ matrices;
	renderer::commands_ commands;
	renderer::instance_offsets_ offsets;
};

struct game_state
{
	new_input::action_owner player1;
	bool is_two_players = false;
	glm::vec<2, double> last_cursor_pos{0};
	glm::vec<2, double> current_cursor_pos{0};
	glm::vec<2, double> mouse_delta{0};
	float movement_speed{20};
	float yaw_speed{1};
	glm::mat4 perspective;
	renderer::camera_ubo mubo;
	glm::mat4 *player1_transform{};
	renderer_handles render_handles;
	int32_t nr_draw_commands;
};

#define gs /*Get a ref to game_state */                                        \
	(*static_cast<game1::game_state *>(state->user_state))

enum class input_state : uint8_t
{
	YAxis,
	XAxis,
	Quit,
	ToggleSplitScreen,
	ToggleLineMode,
	MightyAction,
	Change,
	ToggleCursor,
	UOB = 20, // Editor uses 20+. This isn't very good ik.
};

void bind_inputs(new_input::action_owner player1) noexcept
{
	{ // Scope where I'm using new_input namespace for temp stuff
		using namespace new_input;

		// Key, When it should be marked as changed, State, Effect, initial
		// state
		// --- Player 1
		meta_key forward{player1, (key_state_t)key_state::PressedAndReleased,
		                 (state_idx)input_state::YAxis, action_effect::Negative,
		                 key_state::Up};
		meta_key backward{player1, (key_state_t)key_state::PressedAndReleased,
		                  (state_idx)input_state::YAxis,
		                  action_effect::Positive, key_state::Up};
		meta_key right{player1, (key_state_t)key_state::PressedAndReleased,
		               (state_idx)input_state::XAxis, action_effect::Positive,
		               key_state::Up};
		meta_key left{player1, (key_state_t)key_state::PressedAndReleased,
		              (state_idx)input_state::XAxis, action_effect::Negative,
		              key_state::Up};
		// --- Player1 end

		// --- Player1
		bind(key::Up, forward);
		bind(key::W, forward);
		bind(key::S, backward);
		bind(key::D, right);
		bind(key::A, left);
		// --- Player1 end
	}
}

// void create_scenes(mid::game_scene &out_game_scene1,
//                    mid::game_scene &out_game_scene2) noexcept
// {
// 	const char *textures[]{
// 		"asset/model/plank.jpg",
// 		"asset/model/bamboo.jpg",
// 		"asset/model/panel.jpg",
// 	};
// 	const char *models[]{
// 		"asset/model/cube.obj",
// 		"asset/model/tree.obj",
// 		"asset/model/StoneGolem.obj",
// 	};

// 	mid::scene_input game_scene_input{
// 		1024,   textures,          std::size(textures),
// 		models, std::size(models), "asset/scene/scene1.sid"};

// 	mid::scene_input game_scene_input2{
// 		1024,   textures,          std::size(textures),
// 		models, std::size(models), "asset/scene/scene2.sid"};

// 	mid::create_game_scene(game_scene_input, out_game_scene1);
// 	mid::create_game_scene(game_scene_input2, out_game_scene2);
// }

void create_shader(renderer::shader_program &out_shader) noexcept
{
	std::string glsl_semantics{};
	util::read_file(GLSL_SEMANTICS_STR, glsl_semantics);

	const char *vertex_shader_path{"shader/basic.vert"};
	const char *fragment_shader_path{"shader/basic.frag"};
	CHECK(renderer::create_program(glsl_semantics, vertex_shader_path,
	                               fragment_shader_path, out_shader),
	      "Failed to create shader program");
}

void create_mubo(MinE::engine_state_ *state) noexcept
{
	constexpr float near{0.1f}, far{100.0f};
	constexpr float fov{glm::radians(45.0f)};

	glm::mat4 perspective = glm::perspective(
		fov, platform::get_aspect(state->window, gs.is_two_players), near, far);

	gs.mubo = renderer::create_matrix_ubo();
	renderer::upload_projection(gs.mubo, glm::value_ptr(perspective));
}

// inline ecs::storage &
// get_storage(MinE::opaque_ecs_storage &opaque_storage) noexcept
// {
// 	return *reinterpret_cast<ecs::storage *>(opaque_storage.mem);
// }

} // namespace game1

void preloop(MinE::engine_state_ *state)
{
#pragma region new_shit
	const char *models[]{
		"asset/model/cube.obj",
		"asset/model/tree.obj",
		"asset/model/StoneGolem.obj",
	};

	am::models_data mesh_data{};
	am::load_models(models, std::size(models), mesh_data, *state->am_state);

	renderer::float_view vertices{
		.data = (decltype(renderer::float_view::data))mesh_data.vertices.data(),
		.bytes = mesh_data.vertices.size()};
	renderer::indices_view indices{
		.data =
			(decltype(renderer::indices_view::data))mesh_data.indices.data(),
		.bytes = mesh_data.indices.size()};
	renderer::upload_models(state->rend_state, vertices, indices);

	const char *textures[]{
		"asset/model/plank.jpg",
		"asset/model/bamboo.jpg",
		"asset/model/panel.jpg",
	};

	const unsigned char *textures_data[std::size(textures)];
	am::load_textures(textures, std::size(textures), textures_data);
	renderer::upload_textures(state->rend_state.tex_storage, 0, textures_data,
	                          std::size(textures_data));

	// constexpr uint32_t texture_size = 1024;
	// const uint32_t texture_count = std::size(textures);
	// renderer::texture3D_ tex3d{};
	// renderer::create_texture3D(texture_size, texture_size,
	//                            renderer::texture_format::RGBA8,
	//                            texture_count, tex3d);

	// std::vector<const unsigned char *> texture_data_arr(texture_count);
	// am::load_textures(textures, texture_count, texture_data_arr.data());
	// renderer::upload_textures(tex3d, 0, texture_data_arr.data(),
	// texture_count);

	// renderer::texture_map_ubo = renderer::create_texture_map(texture_count);

	constexpr float near{0.1f}, far{100.0f};
	constexpr float fov{glm::radians(45.0f)};

	glm::mat4 perspective = glm::perspective(
		fov, platform::get_aspect(state->window, gs.is_two_players), near, far);
	gs.mubo = renderer::create_matrix_ubo();

	renderer::upload_projection(gs.mubo, glm::value_ptr(perspective));

	glm::mat4 view = glm::lookAt(glm::vec3{0, 5, 30}, glm::vec3{0, 5, 0},
	                             glm::vec3{0, 1, 0});
	renderer::upload_view(gs.mubo, glm::value_ptr(view));

	// am::models_data models_data{};
	// am::load_models(models, std::size(models), models_data,
	// *state->am_state);

	// const float *vertex_data = am::get_data(models_data.vertices.front());
	// am::model_data_sizes model_data_sizes = am::get_bytes(models_data);

	// renderer::float_view v_vertices{vertex_data,
	//                                 model_data_sizes.vertices_size};
	// renderer::indices_view v_indices{models_data.indices.data(),
	//                                  model_data_sizes.indices_size};

	// renderer::slot_ used_slots{};
	// renderer::handle_ handle{};
	// CHECK(renderer::upload_objects(v_vertices, v_indices, used_slots,
	// handle),
	//       "Failed to upload objects");

	// core::create_entity_state(state->entity_state, 100);
	// core::add_entity(state, 0, 0);
	// core::add_entity(state, 2, 2);
	// core::add_entity(state, 1, 1);

	// ecs::storage *transform_storage = reinterpret_cast<ecs::storage *>(
	// 	state->entity_state.transform_storage.mem);
	// renderer::float_view models_matrices_view{
	// 	.data = (float *)transform_storage->components.buffer,
	// 	.bytes = transform_storage->components.base};

	// renderer::matrices_handle matrices_handle{};
	// renderer::upload_matrices(models_matrices_view, matrices_handle);

	// auto &mesh_storage =
	// game1::get_storage(state->entity_state.mesh_storage);
	// renderer::command_view cv{.data =
	//                               reinterpret_cast<renderer::draw_command *>(
	// 								  mesh_storage.components.buffer),
	//                           .bytes = mesh_storage.components.base};

	// renderer::commands_handle commands_handle =
	// 	renderer::upload_draw_commands(cv);

	// auto &texture_storage =
	// 	game1::get_storage(state->entity_state.texture_storage);
	// renderer::upload_texture_map_data(
	// 	tex_map_ubo, 0, texture_storage.components.base,
	// 	(uint32_t *)texture_storage.components.buffer);

	// renderer::instance_offsets_ offsets_handle{};
	// std::vector<glm::vec3> instance_offsets{glm::vec3{0}, glm::vec3{0}};
	// CHECK(renderer::upload_instance_offsets(
	// 		  {.data = glm::value_ptr(instance_offsets.front()),
	//            .bytes = instance_offsets.size() *
	//            sizeof(instance_offsets[0])},
	// 		  offsets_handle),
	//       "Failed uploading instance offsets");

	// renderer::slot_ instance_offsets_slot{};
	// renderer::add_instance_offset_attr(handle, used_slots,
	//                                    instance_offsets_slot);

	// renderer::use_texture_map_ubo(tex_map_ubo);
	// renderer::use_matrices(matrices_handle);
	// renderer::use_instance_offsets(handle, instance_offsets_slot,
	//                                offsets_handle);
	// renderer::use_draw_commands(commands_handle);
	// renderer::bind_texture3D(tex3d);

	// gs.render_handles = game1::renderer_handles{
	// 	handle, matrices_handle, commands_handle, offsets_handle};
	// gs.nr_draw_commands =
	// 	(decltype(gs.nr_draw_commands))(cv.bytes /
	//                                     sizeof(renderer::draw_command));

	GOODERT((std::is_same<decltype(gs.nr_draw_commands), int32_t>()),
	        "OpenGL expects number of draw commands to be an int");

	glBindVertexArray(state->rend_state.handle.id);
#pragma endregion

	platform::set_cursor_mode(state->window, platform::cursor_mode::Hidden);

	gs.player1 = new_input::get_new_owner();
	game1::bind_inputs(gs.player1);

	// game1::create_scenes(game->game_scene1, game->game_scene2);
	// gs.current_scene = &game->game_scene1;
	// mid::use_game_scene(*gs.current_scene);

	renderer::shader_program shader{};
	game1::create_shader(shader);

	// game1::create_mubo(state);

	glfwSetCursorPos(state->window.platform_window,
	                 (double)state->window.width / 2,
	                 (double)state->window.height / 2);
	glfwGetCursorPos(state->window.platform_window, &gs.current_cursor_pos.x,
	                 &gs.current_cursor_pos.y);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	glUseProgram(shader.program);
	// glBindVertexArray(gs.current_scene->model_collection.handle.id);

	// CHECK(ecs::get_component_chill(*transform_storage, {0},
	// sizeof(glm::mat4),
	//                                (void **)&gs.player1_transform),
	//       "Couldn't get player transform");
}

void update(MinE::engine_state_ *state)
{
	// auto p1_dirty_inp_states = new_input::get_dirty_actions(gs.player1);
	// for (auto &action_data : p1_dirty_inp_states)
	// {
	// switch (action_data.action)
	// {
	// case (new_input::state_idx)game1::input_state::YAxis:
	// {
	// 	gs.pc->movement.y = action_data.value;
	// }
	// break;

	// case (new_input::state_idx)game1::input_state::XAxis:
	// {
	// 	gs.pc->movement.x = action_data.value;
	// }
	// break;

	// default:
	// {
	// 	LOG("Implementation for player input is missing for: "
	// 	    << action_data.action);
	// }
	// break;
	// }
	// }
#pragma endregion

#pragma region handle-input
	gs.last_cursor_pos = gs.current_cursor_pos;
	glfwGetCursorPos(state->window.platform_window, &gs.current_cursor_pos.x,
	                 &gs.current_cursor_pos.y);

	gs.mouse_delta = gs.current_cursor_pos - gs.last_cursor_pos;

	// if (gs.mouse_delta != glm::vec<2, double>(0))
	// {
	// 	const glm::vec<2, double> rotation =
	// 		gs.mouse_delta * (double)gs.yaw_speed *
	// 		platform::delta_time(state->timer) * -1.;

	// 	*gs.player1_transform *=
	// 		glm::rotate(glm::mat4{1}, (float)rotation.y, glm::vec3{1, 0, 0});

	// 	glm::vec3 player1_up =
	// 		glm::inverse(*gs.player1_transform) * glm::vec4(0, 1, 0, 0);
	// 	*gs.player1_transform *=
	// 		glm::rotate(glm::mat4{1}, (float)rotation.x, player1_up);
	// }

	// if (gs.pc->movement != glm::vec<2, int32_t>{0})
	// {
	// 	glm::vec<2, float> normalized_inp{
	// 		glm::normalize(glm::vec<2, float>(gs.pc->movement))};

	// 	glm::vec3 movement = glm::vec3{normalized_inp.x, 0, normalized_inp.y};

	// 	movement *= static_cast<float>(gs.movement_speed *
	// 	                               platform::delta_time(state->timer));
	// 	*gs.player1_transform = glm::translate(*gs.player1_transform, movement);
	// }
#pragma endregion

#pragma region logic
	// Static counter just for now
	static constinit double counter{0};
	++counter;

	// auto comp_it{ecs::comp_begin<glm::mat4>(
	// 	game1::get_storage(state->entity_state.transform_storage))};
	// auto end_comp_it{ecs::comp_end<glm::mat4>(
	// 	game1::get_storage(state->entity_state.transform_storage))};

	// for (; comp_it != end_comp_it; ++comp_it)
	// {
	// 	const float move = 0.02f * sin(static_cast<float>(counter) * 0.025f);
	// 	glm::vec3 comp_move =
	// 		glm::inverse(comp_it.get()) * glm::vec4{0, move, 0, 0};
	// 	comp_it.get() = glm::translate(comp_it.get(), comp_move);
	// }

	// Skipping sizeof(glm::mat4) to ignore the player's transform
	// renderer::float_view update_view{
	// 	.data = reinterpret_cast<float *>(
	// 		game1::get_storage(state->entity_state.transform_storage)
	// 			.components.buffer),
	// 	.bytes = game1::get_storage(state->entity_state.transform_storage)
	//                  .components.base,
	// };

	// renderer::update_matrices(gs.render_handles.matrices, 0, update_view);
#pragma region logic
}

void render(MinE::engine_state_ *state)
{
	glScissor(0, 0, state->window.width / (gs.is_two_players ? 2 : 1),
	          state->window.height);
	// renderer::upload_view(gs.mubo,
	//                       glm::value_ptr(glm::inverse(*gs.player1_transform)));

	glClearColor(0.8f, 0.12f, 0.12f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glViewport(0, 0, state->window.width / (gs.is_two_players ? 2 : 1),
	           state->window.height);

	renderer::draw_scene(
		state->scenes_state.scenes.data[state->scenes_state.current.index]
			.rend_data);
	// glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, 0,
	//                             gs.nr_draw_commands,
	//                             sizeof(renderer::draw_command));
}

void destroy(MinE::engine_state_ *) {}

int main(int, char **)
{
	MinE::game_callbacks_ game_functions{};
	game_functions.preloop_func = &preloop;
	game_functions.update_func = &update;
	game_functions.render_func = &render;
	game_functions.destroy_func = &destroy;

	game1::game_state game_state{};
	MinE::go(&game_functions, (void *)&game_state);
}

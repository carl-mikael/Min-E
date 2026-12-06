#pragma once
#include "bindInput.h"

#include "assetManager.h"
#include "core/sceneFace.h"
#include "macros.h"
#include "minE.h"
#include "platform/platform.h"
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
struct game_state
{
	new_input::action_owner player1;
	glm::vec<2, double> last_cursor_pos{0};
	glm::vec<2, double> current_cursor_pos{0};
	glm::vec<2, double> mouse_delta{0};
	float movement_speed{20};
	float yaw_speed{1};
	glm::mat4 perspective;
	renderer::camera_ubo mubo;
	int32_t nr_draw_commands;
};

#define gs /*Get a ref to game_state */                                        \
	(*static_cast<game1::game_state *>(state->user_state))

void create_shader(renderer::shader_program &out_shader) noexcept
{
	std::string glsl_semantics{};
	util::read_file("src/" GLSL_SEMANTICS_STR, glsl_semantics);

	const char *vertex_shader_path{"shader/basic.vert"};
	const char *fragment_shader_path{"shader/basic.frag"};
	CHECK(renderer::create_program(glsl_semantics, vertex_shader_path,
	                               fragment_shader_path, out_shader),
	      "Failed to create shader program");
}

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
		.bytes = mesh_data.bytes.vertices_size};
	renderer::uint_view_ indices{
		.data = (decltype(renderer::uint_view_::data))mesh_data.indices.data(),
		.bytes = mesh_data.bytes.indices_size};

	constexpr const uint32_t offsets = 0;
	renderer::upload_models(state->rend_state, offsets, vertices, offsets,
	                        indices);

	const char *textures[]{
		"asset/model/plank.jpg",
		"asset/model/bamboo.jpg",
		"asset/model/panel.jpg",
	};

	const unsigned char *textures_data[std::size(textures)];
	am::load_textures(*state->am_state, textures, std::size(textures),
	                  textures_data);

	renderer::upload_textures(state->rend_state.tex_storage, 0, textures_data,
	                          std::size(textures_data));

	core::scene_input_ scene_input{"asset/scene/written.sid", 100, 0};
	core::scene_handle_ scene{};
	core::add_scene(state, scene_input, scene);
	// Set scene to first scene
	core::set_scene(state, scene);

	constexpr const float near{0.1f}, far{100.0f};
	constexpr const float fov{glm::radians(45.0f)};

	constexpr const bool is_two_players = false;
	glm::mat4 perspective = glm::perspective(
		fov, platform::get_aspect(state->window, is_two_players), near, far);
	gs.mubo = renderer::create_matrix_ubo();

	renderer::upload_projection(gs.mubo, glm::value_ptr(perspective));

	glm::mat4 view = glm::lookAt(glm::vec3{0, 5, 30}, glm::vec3{0, 5, 0},
	                             glm::vec3{0, 1, 0});
	renderer::upload_view(gs.mubo, glm::value_ptr(view));

	GOODERT((std::is_same<decltype(gs.nr_draw_commands), int32_t>()),
	        "OpenGL expects number of draw commands to be an int");
#pragma endregion

	platform::set_cursor_mode(state->window, platform::cursor_mode::Hidden);

	gs.player1 = new_input::get_new_owner();
	game1::bind_inputs(gs.player1);

	renderer::shader_program shader{};
	game1::create_shader(shader);

	glfwSetCursorPos(state->window.platform_window,
	                 (double)state->window.width / 2,
	                 (double)state->window.height / 2);
	glfwGetCursorPos(state->window.platform_window, &gs.current_cursor_pos.x,
	                 &gs.current_cursor_pos.y);

	renderer::use_shader(shader);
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
	// static constinit double counter{0};
	// ++counter;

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

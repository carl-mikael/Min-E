#pragma once
#include "minE.h"

#include "glm/geometric.hpp"
#include "glm/matrix.hpp"
#include "input/new_input.h"
#include "mid/mid.h"
#include "renderer/renderer.h"
#include "util/arena.h"
#include "util/ecs.h"
#include <cassert>
#include <cstddef>
#include <cstring>
#include <ctime>
#include <string>
#include <unordered_map>
#include <utility>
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
	mid::game_scene game_scene1{};
	mid::game_scene game_scene2{};
	mid::game_scene *current_scene;
	new_input::action_owner admin;
	new_input::action_owner player1;
	bool is_two_players = false;
	bool line_mode = false;
	glm::vec<2, double> last_cursor_pos{0};
	glm::vec<2, double> current_cursor_pos{0};
	glm::vec<2, double> mouse_delta{0};
	float movement_speed{20};
	float yaw_speed{1};
	glm::mat4 perspective;
	renderer::camera_ubo mubo;
	mid::player_component *pc{};
	glm::mat4 *player1_transform{};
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
};

void bind_inputs(new_input::action_owner player1,
                 new_input::action_owner admin) noexcept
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

		// --- Admin
		meta_key close{admin, (key_state_t)key_state::Pressed,
		               (state_idx)input_state::Quit, action_effect::Toggle,
		               key_state::Up};

		meta_key toggle_split_screen{admin, (key_state_t)key_state::Pressed,
		                             (state_idx)input_state::ToggleSplitScreen,
		                             action_effect::Toggle, key_state::Up};

		meta_key toggle_line_mode{admin, (key_state_t)key_state::Pressed,
		                          (state_idx)input_state::ToggleLineMode,
		                          action_effect::Toggle, key_state::Up};

		meta_key mighty_action{admin, (key_state_t)key_state::Pressed,
		                       (state_idx)input_state::MightyAction,
		                       action_effect::Toggle, key_state::Up};

		meta_key change{admin, (key_state_t)key_state::Pressed,
		                (state_idx)input_state::Change, action_effect::Toggle,
		                key_state::Up};

		meta_key toggle_cursor{admin, (key_state_t)key_state::Pressed,
		                       (state_idx)input_state::ToggleCursor,
		                       action_effect::Toggle, key_state::Up};
		// --- Admin end

		// --- Player1
		bind(key::Up, forward);
		bind(key::W, forward);
		bind(key::S, backward);
		bind(key::D, right);
		bind(key::A, left);
		// --- Player1 end

		// --- Admin
		bind(key::ESC, close);
		bind(key::Space, toggle_split_screen);
		bind(key::F, toggle_line_mode);
		bind(key::M, mighty_action);
		bind(key::L, change);
		bind(key::T, toggle_cursor);
		// --- Admin end
	}
}

void create_scenes(mid::game_scene &out_game_scene1,
                   mid::game_scene &out_game_scene2) noexcept
{
	const char *textures[]{
		"asset/model/plank.jpg",
		"asset/model/bamboo.jpg",
		"asset/model/panel.jpg",
	};
	const char *models[]{
		"asset/model/cube.obj",
		"asset/model/tree.obj",
		"asset/model/StoneGolem.obj",
	};

	mid::scene_input game_scene_input{
		1024,   textures,          std::size(textures),
		models, std::size(models), "asset/scene/scene1.sid"};

	mid::scene_input game_scene_input2{
		1024,   textures,          std::size(textures),
		models, std::size(models), "asset/scene/scene2.sid"};

	mid::create_game_scene(game_scene_input, out_game_scene1);
	mid::create_game_scene(game_scene_input2, out_game_scene2);
}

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

} // namespace game1

void preloop(MinE::engine_state_ *state)
{
	game1::game_state *game = new game1::game_state;
	state->user_state = game;

	platform::set_cursor_mode(state->window, platform::cursor_mode::Hidden);

	game->admin = new_input::get_new_owner();
	game->player1 = new_input::get_new_owner();
	game1::bind_inputs(game->player1, game->admin);

	game1::create_scenes(game->game_scene1, game->game_scene2);
	gs.current_scene = &game->game_scene1;
	mid::use_game_scene(*gs.current_scene);

	renderer::shader_program shader{};
	game1::create_shader(shader);

	game1::create_mubo(state);

	glfwSetCursorPos(state->window.platform_window,
	                 (double)state->window.width / 2,
	                 (double)state->window.height / 2);
	glfwGetCursorPos(state->window.platform_window, &game->current_cursor_pos.x,
	                 &game->current_cursor_pos.y);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	glUseProgram(shader.program);
	glBindVertexArray(gs.current_scene->model_collection.handle.id);

	CHECK(ecs::get_component_chill(gs.current_scene->entity_data.player_storage,
	                               {0}, sizeof(mid::player_component),
	                               (void **)&gs.pc),
	      "Couldn't get player component");

	CHECK(ecs::get_component_chill(
			  gs.current_scene->entity_data.transform_storage, {0},
			  sizeof(glm::mat4), (void **)&gs.player1_transform),
	      "Couldn't get player transform");
}

void update(MinE::engine_state_ *state)
{
	constexpr float near{0.1f}, far{100.0f};
	constexpr float fov{glm::radians(45.0f)};

	auto admin_dirty_inp_states = new_input::get_dirty_actions(gs.admin);

	for (auto &action_data : admin_dirty_inp_states)
	{
		switch (action_data.action)
		{
		case (new_input::state_idx)game1::input_state::Quit:
		{
			LOG("Queueing close");
			platform::qclose(state->window);
		}
		break;

		case (new_input::state_idx)game1::input_state::ToggleSplitScreen:
		{
			LOG("Space! - Changing player count");
			gs.is_two_players = !gs.is_two_players;

			if (gs.is_two_players)
			{
				glEnable(GL_SCISSOR_TEST);
			}
			else
			{
				glDisable(GL_SCISSOR_TEST);
			}

			gs.perspective = glm::perspective(
				fov, platform::get_aspect(state->window, gs.is_two_players),
				near, far);

			glNamedBufferSubData(gs.mubo.handle, 0, sizeof(glm::mat4),
			                     glm::value_ptr(gs.perspective));
		}
		break;

		case (new_input::state_idx)game1::input_state::ToggleLineMode:
		{
			LOG("ToggleLineMode");
			gs.line_mode = !gs.line_mode;
			glPolygonMode(GL_FRONT_AND_BACK, gs.line_mode ? GL_LINE : GL_FILL);
		}
		break;

		case (new_input::state_idx)game1::input_state::MightyAction:
		{
			LOG("Might Action");
			auto &mesh_components =
				gs.current_scene->entity_data.mesh_storage.components;
			renderer::draw_command *command1{};
			mem::get_obj_at_chill(mesh_components,
			                      sizeof(renderer::draw_command), 0,
			                      (void **)&command1);

			const size_t last_comp_index = mem::get_last_e_idx(
				mesh_components, sizeof(renderer::draw_command));

			renderer::draw_command *command2{};
			mem::get_obj_at_chill(mesh_components,
			                      sizeof(renderer::draw_command),
			                      last_comp_index, (void **)&command2);

			std::swap(*command1, *command2);

			renderer::command_view cv1{
				.data = reinterpret_cast<renderer::draw_command *>(
					mesh_components.buffer),
				.bytes = sizeof(renderer::draw_command)};

			const size_t last_comp_base =
				mesh_components.base - sizeof(renderer::draw_command);

			renderer::command_view cv2{
				.data = reinterpret_cast<renderer::draw_command *>(
					mesh_components.buffer + last_comp_base),
				.bytes = sizeof(renderer::draw_command)};

			renderer::update_draw_commands(
				cv1, 0, gs.current_scene->draw_info.commands_handle);
			renderer::update_draw_commands(
				cv2, last_comp_base,
				gs.current_scene->draw_info.commands_handle);
		}
		break;

		case (new_input::state_idx)game1::input_state::Change:
		{
			LOG("Changing!");
			gs.current_scene = (gs.current_scene == &gs.game_scene1)
			                       ? &gs.game_scene2
			                       : &gs.game_scene1;

			mid::use_game_scene(*gs.current_scene);
			glBindVertexArray(gs.current_scene->model_collection.handle.id);
		}
		break;

		case (new_input::state_idx)game1::input_state::ToggleCursor:
		{
			LOG("Toggle cursor mode");
			const platform::cursor_mode current_mode =
				platform::get_cursor_mode(state->window);
			platform::set_cursor_mode(
				state->window, current_mode == platform::cursor_mode::Normal
								   ? platform::cursor_mode::Hidden
								   : platform::cursor_mode::Normal);
		}
		break;

		default:
		{
			LOG("Implementation for admin input is missing for: "
			    << action_data.action);
		}
		break;
		}
	}

	auto p1_dirty_inp_states = new_input::get_dirty_actions(gs.player1);
	for (auto &action_data : p1_dirty_inp_states)
	{
		switch (action_data.action)
		{
		case (new_input::state_idx)game1::input_state::YAxis:
		{
			gs.pc->movement.y = action_data.value;
		}
		break;

		case (new_input::state_idx)game1::input_state::XAxis:
		{
			gs.pc->movement.x = action_data.value;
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
#pragma endregion

#pragma region handle-input
	gs.last_cursor_pos = gs.current_cursor_pos;
	glfwGetCursorPos(state->window.platform_window, &gs.current_cursor_pos.x,
	                 &gs.current_cursor_pos.y);

	gs.mouse_delta = gs.current_cursor_pos - gs.last_cursor_pos;

	if (gs.mouse_delta != glm::vec<2, double>(0))
	{
		const glm::vec<2, double> rotation =
			gs.mouse_delta * (double)gs.yaw_speed *
			platform::delta_time(state->timer) * -1.;

		*gs.player1_transform *=
			glm::rotate(glm::mat4{1}, (float)rotation.y, glm::vec3{1, 0, 0});

		glm::vec3 player1_up =
			glm::inverse(*gs.player1_transform) * glm::vec4(0, 1, 0, 0);
		*gs.player1_transform *=
			glm::rotate(glm::mat4{1}, (float)rotation.x, player1_up);
	}

	if (gs.pc->movement != glm::vec<2, int32_t>{0})
	{
		glm::vec<2, float> normalized_inp{
			glm::normalize(glm::vec<2, float>(gs.pc->movement))};

		glm::vec3 movement = glm::vec3{normalized_inp.x, 0, normalized_inp.y};

		movement *= static_cast<float>(gs.movement_speed *
		                               platform::delta_time(state->timer));
		*gs.player1_transform = glm::translate(*gs.player1_transform, movement);
	}
#pragma endregion

#pragma region logic
	// Static counter just for now
	static constinit double counter{0};
	++counter;

	auto comp_it{ecs::comp_begin<glm::mat4>(
		gs.current_scene->entity_data.transform_storage)};
	auto end_comp_it{ecs::comp_end<glm::mat4>(
		gs.current_scene->entity_data.transform_storage)};

	// Skip first comp (++comp_it) as we assume that's the player, as we
	// want to bounce all transforms except the players. Because it would be
	// annoying/weird.
	for (++comp_it; comp_it != end_comp_it; ++comp_it)
	{
		const float move = 0.02f * sin(static_cast<float>(counter) * 0.025f);
		glm::vec3 comp_move =
			glm::inverse(comp_it.get()) * glm::vec4{0, move, 0, 0};
		comp_it.get() = glm::translate(comp_it.get(), comp_move);
	}

	// Skipping sizeof(glm::mat4) to ignore the player's transform
	renderer::float_view update_view{
		.data = reinterpret_cast<float *>(
			gs.current_scene->entity_data.transform_storage.components.buffer +
			sizeof(glm::mat4)),
		.bytes =
			gs.current_scene->entity_data.transform_storage.components.base -
			sizeof(glm::mat4),
	};

	// Update all matrices but the first one (skipping ther player's
	// transform), since we bounce their transform every frame
	renderer::update_matrices(gs.current_scene->draw_info.matrices_handle,
	                          sizeof(glm::mat4), update_view);
#pragma region logic
}

void render(MinE::engine_state_ *state)
{
	glScissor(0, 0, state->window.width / (gs.is_two_players ? 2 : 1),
	          state->window.height);
	renderer::upload_view(gs.mubo,
	                      glm::value_ptr(glm::inverse(*gs.player1_transform)));

	glClearColor(0.8f, 0.12f, 0.12f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glViewport(0, 0, state->window.width / (gs.is_two_players ? 2 : 1),
	           state->window.height);

	glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, 0,
	                            gs.current_scene->draw_info.nr_commands,
	                            sizeof(renderer::draw_command));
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

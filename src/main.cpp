#pragma once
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
#include "platform/platform.h"
#include "util/util.h"
#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <glm/glm.hpp>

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

int main(int, char **)
{
	bool is_two_players = false;
	bool line_mode = false;
	glm::vec<2, double> last_cursor_pos{0};
	glm::vec<2, double> current_cursor_pos{0};
	glm::vec<2, double> mouse_delta{0};
	constexpr float movement_speed{20};
	constexpr float yaw_speed{1};
	platform::tick_timer timer{};

	platform::window_data window{};
	CHECK(platform::init(800, 600, window, new_input::key_callback),
	      "Platform init failed");

	platform::set_cursor_mode(window, platform::cursor_mode::Hidden);

#pragma region new_input
	new_input::action_owner admin = new_input::get_new_owner();
	new_input::action_owner player1 = new_input::get_new_owner();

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
#pragma endregion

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

	mid::game_scene game_scene1{};
	mid::game_scene game_scene2{};
	mid::create_game_scene(game_scene_input, game_scene1);
	mid::create_game_scene(game_scene_input2, game_scene2);

	mid::game_scene *current_scene = &game_scene1;
	mid::use_game_scene(*current_scene);

#pragma region create-shader
	renderer::shader_program shader{};
	std::string glsl_semantics{};
	util::read_file(GLSL_SEMANTICS_STR, glsl_semantics);

	const char *vertex_shader_path{"shader/basic.vert"};
	const char *fragment_shader_path{"shader/basic.frag"};
	CHECK(renderer::create_program(glsl_semantics, vertex_shader_path,
	                               fragment_shader_path, shader),
	      "Failed to create shader program");
#pragma endregion

#pragma region camera
	constexpr float near{0.1f}, far{100.0f};
	constexpr float fov{glm::radians(45.0f)};

	glm::mat4 perspective = glm::perspective(
		fov, platform::get_aspect(window, is_two_players), near, far);

	renderer::camera_ubo mubo = renderer::create_matrix_ubo();
	renderer::upload_projection(mubo, glm::value_ptr(perspective));
#pragma endregion

	glfwSetCursorPos(window.platform_window, (double)window.width / 2,
	                 (double)window.height / 2);
	glfwGetCursorPos(window.platform_window, &current_cursor_pos.x,
	                 &current_cursor_pos.y);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	glUseProgram(shader.program);
	glBindVertexArray(current_scene->model_collection.handle.id);
	while (platform::update(window, timer))
	{
		mid::player_component *pc{};
		CHECK(ecs::get_component_chill(
				  current_scene->entity_data.player_storage, {0},
				  sizeof(mid::player_component), (void **)&pc),
		      "Couldn't get player component");

		glm::mat4 *player1_transform{};
		CHECK(ecs::get_component_chill(
				  current_scene->entity_data.transform_storage, {0},
				  sizeof(glm::mat4), (void **)&player1_transform),
		      "Couldn't get player transform");

#pragma region new_input
		auto admin_dirty_inp_states = new_input::get_dirty_actions(admin);
		for (auto &action_data : admin_dirty_inp_states)
		{
			switch (action_data.action)
			{
			case (new_input::state_idx)input_state::Quit:
			{
				LOG("Queueing close");
				platform::qclose(window);
			}
			break;

			case (new_input::state_idx)input_state::ToggleSplitScreen:
			{
				LOG("Space! - Changing player count");
				is_two_players = !is_two_players;

				if (is_two_players)
				{
					glEnable(GL_SCISSOR_TEST);
				}
				else
				{
					glDisable(GL_SCISSOR_TEST);
				}

				perspective = glm::perspective(
					fov, platform::get_aspect(window, is_two_players), near,
					far);

				glNamedBufferSubData(mubo.handle, 0, sizeof(glm::mat4),
				                     glm::value_ptr(perspective));
			}
			break;

			case (new_input::state_idx)input_state::ToggleLineMode:
			{
				line_mode = !line_mode;
				glPolygonMode(GL_FRONT_AND_BACK, line_mode ? GL_LINE : GL_FILL);
			}
			break;

			case (new_input::state_idx)input_state::MightyAction:
			{
				auto &mesh_components =
					current_scene->entity_data.mesh_storage.components;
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
					cv1, 0, current_scene->draw_info.commands_handle);
				renderer::update_draw_commands(
					cv2, last_comp_base,
					current_scene->draw_info.commands_handle);
			}
			break;

			case (new_input::state_idx)input_state::Change:
			{
				LOG("Changing!");
				current_scene = (current_scene == &game_scene1) ? &game_scene2
				                                                : &game_scene1;

				mid::use_game_scene(*current_scene);
				glBindVertexArray(current_scene->model_collection.handle.id);
			}
			break;

			case (new_input::state_idx)input_state::ToggleCursor:
			{
				const platform::cursor_mode current_mode =
					platform::get_cursor_mode(window);
				platform::set_cursor_mode(
					window, current_mode == platform::cursor_mode::Normal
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

		auto p1_dirty_inp_states = new_input::get_dirty_actions(player1);
		for (auto &action_data : p1_dirty_inp_states)
		{
			switch (action_data.action)
			{
			case (new_input::state_idx)input_state::YAxis:
			{
				pc->movement.y = action_data.value;
			}
			break;

			case (new_input::state_idx)input_state::XAxis:
			{
				pc->movement.x = action_data.value;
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
		last_cursor_pos = current_cursor_pos;
		glfwGetCursorPos(window.platform_window, &current_cursor_pos.x,
		                 &current_cursor_pos.y);

		mouse_delta = current_cursor_pos - last_cursor_pos;

		if (mouse_delta != glm::vec<2, double>(0))
		{
			const glm::vec<2, double> rotation =
				mouse_delta * (double)yaw_speed * platform::delta_time(timer) *
				-1.;

			*player1_transform *= glm::rotate(glm::mat4{1}, (float)rotation.y,
			                                  glm::vec3{1, 0, 0});

			glm::vec3 player1_up =
				glm::inverse(*player1_transform) * glm::vec4(0, 1, 0, 0);
			*player1_transform *=
				glm::rotate(glm::mat4{1}, (float)rotation.x, player1_up);
		}

		if (pc->movement != glm::vec<2, int32_t>{0})
		{
			glm::vec<2, float> normalized_inp{
				glm::normalize(glm::vec<2, float>(pc->movement))};

			glm::vec3 movement =
				glm::vec3{normalized_inp.x, 0, normalized_inp.y};

			movement *= static_cast<float>(movement_speed *
			                               platform::delta_time(timer));
			*player1_transform = glm::translate(*player1_transform, movement);
		}
#pragma endregion

#pragma region logic
		// Static counter just for now
		static constinit double counter{0};
		++counter;

		auto comp_it{ecs::comp_begin<glm::mat4>(
			current_scene->entity_data.transform_storage)};
		auto end_comp_it{ecs::comp_end<glm::mat4>(
			current_scene->entity_data.transform_storage)};

		// Skip first comp (++comp_it) as we assume that's the player, as we
		// want to bounce all transforms except the players. Because it would be
		// annoying/weird.
		for (++comp_it; comp_it != end_comp_it; ++comp_it)
		{
			const float move =
				0.02f * sin(static_cast<float>(counter) * 0.025f);
			glm::vec3 comp_move =
				glm::inverse(comp_it.get()) * glm::vec4{0, move, 0, 0};
			comp_it.get() = glm::translate(comp_it.get(), comp_move);
		}

		// Skipping sizeof(glm::mat4) to ignore the player's transform
		renderer::float_view update_view{
			.data = reinterpret_cast<float *>(
				current_scene->entity_data.transform_storage.components.buffer +
				sizeof(glm::mat4)),
			.bytes =
				current_scene->entity_data.transform_storage.components.base -
				sizeof(glm::mat4),
		};

		// Update all matrices but the first one (skipping ther player's
		// transform), since we bounce their transform every frame
		renderer::update_matrices(current_scene->draw_info.matrices_handle,
		                          sizeof(glm::mat4), update_view);
#pragma region logic

#pragma region first-player
		glScissor(0, 0, window.width / (is_two_players ? 2 : 1), window.height);
		renderer::upload_view(mubo,
		                      glm::value_ptr(glm::inverse(*player1_transform)));

		glClearColor(0.8f, 0.12f, 0.12f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glViewport(0, 0, window.width / (is_two_players ? 2 : 1),
		           window.height);

		glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, 0,
		                            current_scene->draw_info.nr_commands,
		                            sizeof(renderer::draw_command));
#pragma endregion
	}

	mid::destroy_game_scene(game_scene1);
	mid::destroy_game_scene(game_scene2);
	platform::terminate();
	return 0;
}

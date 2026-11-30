#pragma once
#include "glm/geometric.hpp"
#include "glm/matrix.hpp"
#include "input/input.h"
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

int main(int, char **)
{
	bool is_two_players = false;
	bool line_mode = false;
	int yaw_input2{0};
	glm::vec<2, double> last_cursor_pos{0};
	glm::vec<2, double> current_cursor_pos{0};
	glm::vec<2, double> mouse_delta{0};
	glm::vec3 movement_input2{0};
	platform::tick_timer timer{};

	platform::window_data window{};
	if (!platform::init(800, 600, window))
	{
		LOG("platform::init failed");
		return -1;
	}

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

	mid::game_scene game_scene{};
	mid::create_game_scene(game_scene_input, game_scene);
	mid::use_game_scene(game_scene);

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

#pragma region input_ctx
	constexpr float movement_speed{20};
	constexpr float yaw_speed{1};

	input::input_owner player_1{};
	input::input_owner player_2{};
	input::get_owner(player_1);
	input::get_owner(player_2);

	struct switch_player_count_context
	{
		bool *is_two_players;
		renderer::camera_ubo *mubo;
		platform::window_data *window;
	} spcc;

	spcc.is_two_players = &is_two_players;
	spcc.mubo = &mubo;
	spcc.window = &window;

	struct switch_mesh_ctx
	{
		ecs::storage *mesh_storage;
		renderer::commands_handle *commands_handle;
	} smc;

	smc.mesh_storage = &game_scene.entity_data.mesh_storage;
	smc.commands_handle = &game_scene.draw_info.commands_handle;

	struct player_input_ctx
	{
		ecs::storage &player_storage;
		const ecs::entity player;
	};
	player_input_ctx player1_input_ctx{
		.player_storage = game_scene.entity_data.player_storage, .player = {0}};
#pragma endregion

#pragma region admin_input
	input::bind_key(player_1, GLFW_KEY_ESCAPE, GLFW_PRESS, &window,
	                [](void *data, int)
	                {
						glfwSetWindowShouldClose(
							((platform::window_data *)data)->platform_window,
							true);
					});

	input::bind_key(
		player_1, GLFW_KEY_SPACE, GLFW_PRESS, &spcc,
		[](void *data, int new_state)
		{
			if (new_state != GLFW_PRESS)
			{
				return;
			}

			LOG("Space! - Changing player count");
			auto spcc = (switch_player_count_context *)data;
			*spcc->is_two_players = !*spcc->is_two_players;

			if (*spcc->is_two_players)
			{
				glEnable(GL_SCISSOR_TEST);
			}
			else
			{
				glDisable(GL_SCISSOR_TEST);
			}

			glm::mat4 perspective = glm::perspective(
				fov, platform::get_aspect(*spcc->window, *spcc->is_two_players),
				near, far);

			glNamedBufferSubData(spcc->mubo->handle, 0, sizeof(glm::mat4),
		                         glm::value_ptr(perspective));
		});

	input::bind_key(player_1, GLFW_KEY_F, GLFW_PRESS, &line_mode,
	                [](void *data, int new_state)
	                {
						if (new_state != GLFW_PRESS)
						{
							return;
						}
						LOG("f!");
						bool *line_mode = (bool *)data;
						*line_mode = !*line_mode;
						glPolygonMode(GL_FRONT_AND_BACK,
		                              *line_mode ? GL_LINE : GL_FILL);
					});

	input::bind_key(
		player_1, GLFW_KEY_M, GLFW_PRESS, (void *)&smc,
		[](void *data, int new_state)
		{
			if (new_state != GLFW_PRESS)
			{
				return;
			}

			switch_mesh_ctx &smc = *(switch_mesh_ctx *)data;

			renderer::draw_command *command1{};
			mem::get_obj_at_chill(smc.mesh_storage->components,
		                          sizeof(renderer::draw_command), 0,
		                          (void **)&command1);

			const size_t last_comp_index = mem::get_last_e_idx(
				smc.mesh_storage->components, sizeof(renderer::draw_command));

			renderer::draw_command *command2{};
			mem::get_obj_at_chill(smc.mesh_storage->components,
		                          sizeof(renderer::draw_command),
		                          last_comp_index, (void **)&command2);

			std::swap(*command1, *command2);

			renderer::command_view cv1{
				.data = reinterpret_cast<renderer::draw_command *>(
					smc.mesh_storage->components.buffer),
				.bytes = sizeof(renderer::draw_command)};

			const size_t last_comp_base = smc.mesh_storage->components.base -
		                                  sizeof(renderer::draw_command);

			renderer::command_view cv2{
				.data = reinterpret_cast<renderer::draw_command *>(
					smc.mesh_storage->components.buffer + last_comp_base),
				.bytes = sizeof(renderer::draw_command)};

			renderer::update_draw_commands(cv1, 0, *smc.commands_handle);
			renderer::update_draw_commands(cv2, last_comp_base,
		                                   *smc.commands_handle);
		});
#pragma endregion

#pragma region player_1_input
	input::bind_key(player_1, GLFW_KEY_W, GLFW_PRESS | GLFW_RELEASE,
	                &player1_input_ctx,
	                [](void *data, int new_state)
	                {
						auto pic = (player_input_ctx *)data;
						mid::player_component *pc{};

						CHECK((ecs::get_component_chill(
								  pic->player_storage, pic->player,
								  sizeof(mid::player_component), (void **)&pc)),
		                      "Failed getting player component");

						auto v3 = &pc->movement;

						if (new_state == GLFW_PRESS)
						{
							if ((input::get_key_state(GLFW_KEY_S) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->z = 0;
							}
							else
							{
								v3->z = -1;
							}
						}

						if (new_state == GLFW_RELEASE)
						{
							if ((input::get_key_state(GLFW_KEY_S) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->z = 1;
							}
							else
							{
								v3->z = 0;
							}
						}
					});

	input::bind_key(player_1, GLFW_KEY_S, GLFW_PRESS | GLFW_RELEASE,
	                &player1_input_ctx,
	                [](void *data, int new_state)
	                {
						auto pic = (player_input_ctx *)data;
						mid::player_component *pc{};

						CHECK((ecs::get_component_chill(
								  pic->player_storage, pic->player,
								  sizeof(mid::player_component), (void **)&pc)),
		                      "Failed getting player component");

						auto v3 = &pc->movement;
						if (new_state == GLFW_PRESS)
						{
							if ((input::get_key_state(GLFW_KEY_W) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->z = 0;
							}
							else
							{
								v3->z = 1;
							}
						}

						if (new_state == GLFW_RELEASE)
						{
							if ((input::get_key_state(GLFW_KEY_W) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->z = -1;
							}
							else
							{
								v3->z = 0;
							}
						}
					});

	input::bind_key(player_1, GLFW_KEY_A, GLFW_PRESS | GLFW_RELEASE,
	                &player1_input_ctx,
	                [](void *data, int new_state)
	                {
						auto pic = (player_input_ctx *)data;
						mid::player_component *pc{};

						CHECK((ecs::get_component_chill(
								  pic->player_storage, pic->player,
								  sizeof(mid::player_component), (void **)&pc)),
		                      "Failed getting player component");

						auto v3 = &pc->movement;
						if (new_state == GLFW_PRESS)
						{
							if ((input::get_key_state(GLFW_KEY_D) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->x = 0;
							}
							else
							{
								v3->x = -1;
							}
						}

						if (new_state == GLFW_RELEASE)
						{
							if ((input::get_key_state(GLFW_KEY_D) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->x = 1;
							}
							else
							{
								v3->x = 0;
							}
						}
					});

	input::bind_key(player_1, GLFW_KEY_D, GLFW_PRESS | GLFW_RELEASE,
	                &player1_input_ctx,
	                [](void *data, int new_state)
	                {
						auto pic = (player_input_ctx *)data;
						mid::player_component *pc{};

						CHECK((ecs::get_component_chill(
								  pic->player_storage, pic->player,
								  sizeof(mid::player_component), (void **)&pc)),
		                      "Failed getting player component");

						auto v3 = &pc->movement;

						if (new_state == GLFW_PRESS)
						{
							if ((input::get_key_state(GLFW_KEY_A) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->x = 0;
							}
							else
							{
								v3->x = 1;
							}
						}

						if (new_state == GLFW_RELEASE)
						{
							if ((input::get_key_state(GLFW_KEY_A) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->x = -1;
							}
							else
							{
								v3->x = 0;
							}
						}
					});
#pragma endregion

#pragma region player_2_input
	input::bind_key(player_2, GLFW_KEY_RIGHT, GLFW_PRESS | GLFW_RELEASE,
	                &movement_input2,
	                [](void *data, int new_state)
	                {
						auto v3 = (glm::vec3 *)data;
						if (new_state == GLFW_PRESS)
						{
							if ((input::get_key_state(GLFW_KEY_LEFT) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->x = 0;
							}
							else
							{
								v3->x = 1;
							}
						}

						if (new_state == GLFW_RELEASE)
						{
							if ((input::get_key_state(GLFW_KEY_LEFT) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->x = -1;
							}
							else
							{
								v3->x = 0;
							}
						}
					});

	input::bind_key(player_2, GLFW_KEY_LEFT, GLFW_PRESS | GLFW_RELEASE,
	                &movement_input2,
	                [](void *data, int new_state)
	                {
						auto v3 = (glm::vec3 *)data;
						if (new_state == GLFW_PRESS)
						{
							if ((input::get_key_state(GLFW_KEY_RIGHT) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->x = 0;
							}
							else
							{
								v3->x = -1;
							}
						}

						if (new_state == GLFW_RELEASE)
						{
							if ((input::get_key_state(GLFW_KEY_RIGHT) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->x = 1;
							}
							else
							{
								v3->x = 0;
							}
						}
					});

	input::bind_key(player_2, GLFW_KEY_UP, GLFW_PRESS | GLFW_RELEASE,
	                &movement_input2,
	                [](void *data, int new_state)
	                {
						auto v3 = (glm::vec3 *)data;
						if (new_state == GLFW_PRESS)
						{
							if ((input::get_key_state(GLFW_KEY_DOWN) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->z = 0;
							}
							else
							{
								v3->z = -1;
							}
						}

						if (new_state == GLFW_RELEASE)
						{
							if ((input::get_key_state(GLFW_KEY_DOWN) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->z = 1;
							}
							else
							{
								v3->z = 0;
							}
						}
					});

	input::bind_key(player_2, GLFW_KEY_DOWN, GLFW_PRESS | GLFW_RELEASE,
	                &movement_input2,
	                [](void *data, int new_state)
	                {
						auto v3 = (glm::vec3 *)data;
						if (new_state == GLFW_PRESS)
						{
							if ((input::get_key_state(GLFW_KEY_UP) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->z = 0;
							}
							else
							{
								v3->z = 1;
							}
						}

						if (new_state == GLFW_RELEASE)
						{
							if ((input::get_key_state(GLFW_KEY_UP) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								v3->z = -1;
							}
							else
							{
								v3->z = 0;
							}
						}
					});

	input::bind_key(player_2, GLFW_KEY_RIGHT_SHIFT, GLFW_PRESS | GLFW_RELEASE,
	                &yaw_input2,
	                [](void *data, int new_state)
	                {
						auto &yaw_input = *(int *)data;
						if (new_state == GLFW_PRESS)
						{
							if ((input::get_key_state(GLFW_KEY_END) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								yaw_input = 0;
							}
							else
							{
								yaw_input = 1;
							}
						}

						if (new_state == GLFW_RELEASE)
						{
							if ((input::get_key_state(GLFW_KEY_END) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								yaw_input = -1;
							}
							else
							{
								yaw_input = 0;
							}
						}
					});

	input::bind_key(player_2, GLFW_KEY_END, GLFW_PRESS | GLFW_RELEASE,
	                &yaw_input2,
	                [](void *data, int new_state)
	                {
						auto &yaw_input = *(int *)data;
						if (new_state == GLFW_PRESS)
						{
							if ((input::get_key_state(GLFW_KEY_RIGHT_SHIFT) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								yaw_input = 0;
							}
							else
							{
								yaw_input = -1;
							}
						}

						if (new_state == GLFW_RELEASE)
						{
							if ((input::get_key_state(GLFW_KEY_RIGHT_SHIFT) &
			                     (GLFW_PRESS | GLFW_REPEAT)) != 0)
							{
								yaw_input = 1;
							}
							else
							{
								yaw_input = 0;
							}
						}
					});
#pragma endregion

	glfwSetKeyCallback(window.platform_window,
	                   [](GLFWwindow *, int key, int, int action, int)
	                   { input::execute_action(key, action); });

	glfwSetCursorPos(window.platform_window, (double)window.width / 2,
	                 (double)window.height / 2);
	glfwGetCursorPos(window.platform_window, &current_cursor_pos.x,
	                 &current_cursor_pos.y);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	glUseProgram(shader.program);
	glBindVertexArray(game_scene.model_collection.handle.id);
	while (platform::update(window, timer))
	{
		mid::player_component *pc{};
		CHECK(ecs::get_component_chill(game_scene.entity_data.player_storage,
		                               {0}, sizeof(mid::player_component),
		                               (void **)&pc),
		      "Couldn't get player component");

		glm::mat4 *player1_transform{};
		CHECK(ecs::get_component_chill(game_scene.entity_data.transform_storage,
		                               {0}, sizeof(glm::mat4),
		                               (void **)&player1_transform),
		      "Couldn't get player transform");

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

		if (pc->movement != glm::vec3{0})
		{
			glm::vec3 movement = glm::normalize(pc->movement);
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
			game_scene.entity_data.transform_storage)};
		auto end_comp_it{
			ecs::comp_end<glm::mat4>(game_scene.entity_data.transform_storage)};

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
				game_scene.entity_data.transform_storage.components.buffer +
				sizeof(glm::mat4)),
			.bytes = game_scene.entity_data.transform_storage.components.base -
		             sizeof(glm::mat4),
		};

		// Update all matrices but the first one (skipping ther player's
		// transform), since we bounce their transform every frame
		renderer::update_matrices(game_scene.draw_info.matrices_handle,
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
		                            game_scene.draw_info.nr_commands,
		                            sizeof(renderer::draw_command));
#pragma endregion
	}

	mid::destroy_game_scene(game_scene);
	glfwTerminate();
	return 0;
}

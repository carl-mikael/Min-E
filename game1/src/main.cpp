#pragma once
#include "assetManager.h"
#include "core/sceneFace.h"
#include "input/gInput.h"
#include "input/input.h"
#include "macros.h"
#include "minE.h"
#include "platform/platform.h"
#include "renderer/renderer.h"
#include "util/ecs.h"

#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/fwd.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "glm/trigonometric.hpp"
#include <cassert>
#include <cstdint>
#include <glm/glm.hpp>
#include <iterator>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#define m_gs(state) /*Get a ref to game_state */                               \
	(*static_cast<game1::game_state *>(state->user_state))

namespace temp
{

enum class e_state : uint8_t
{
	Playing,
	Recording,
	Playback,
};

e_state inp_state = e_state::Playing;
// This schuuucks, a vector for each frame, containings that frame's inputs
std::vector<input::dirty_actions_t> inp_record;
uint32_t frame;

} // namespace temp

namespace game1
{

using vec2d = glm::vec<2, double>;
using vec2i = glm::vec<2, int32_t>;

struct player_
{
	input::action_owner inp_handle;
	glm::mat4 transform;
	vec2i movement_inp;
	float movement_speed{20};
	float yaw_speed{1};
};

struct game_state
{
	player_ player1;
	renderer::camera_ camera;
	input::action_owner no_record;
	uint64_t counter;
};

} // namespace game1

void preloop(MinE::engine_state_ *state)
{
	game1::game_state &game_state = m_gs(state);

	m_gs(state).no_record = input::get_new_owner();

#pragma region new_shit
	const char *models[]{
		"asset/model/cube.obj",
		"asset/model/tree.obj",
		"asset/model/StoneGolem.obj",

	};
	core::upload_models_from_disk(state, models, std::size(models));

	const char *textures[]{
		"asset/model/plank.jpg",
		"asset/model/bamboo.jpg",
		"asset/model/panel.jpg",
	};
	core::load_textures(state, textures, std::size(textures));

	core::scene_input_ scene_input{"asset/scene/written.sid", 100, 0};

	core::scene_handle_ scene_handle{};
	core::add_scene(state, scene_input, scene_handle);
	// Set scene to first scene
	core::set_scene(state, scene_handle);

	game_state.player1 = game1::player_{input::get_new_owner(), glm::mat4{1},
	                                    glm::vec2{0}, 20.0f, 1.0f};

	const auto &scene = core::get_current_scene(state->scenes_state);
	const auto &am_scene =
		am::get_scene(state->am_state, {scene.am_handle.value});
	glm::vec3 player1_translation{};
	std::memcpy(glm::value_ptr(player1_translation), am_scene.start_pos,
	            sizeof(am_scene.start_pos));
	game_state.player1.transform =
		glm::translate(game_state.player1.transform, player1_translation);

	constexpr float near{0.1f}, far{100.0f};
	constexpr float fov{glm::radians(45.0f)};

	glm::mat4 perspective = glm::perspective(
		fov, platform::get_aspect(state->pf_state.window, false), near, far);
	game_state.camera = renderer::create_matrix_ubo();

	renderer::upload_projection(game_state.camera, glm::value_ptr(perspective));

	glm::mat4 view = glm::lookAt(glm::vec3{0, 5, 30}, glm::vec3{0, 5, 0},
	                             glm::vec3{0, 1, 0});

	renderer::upload_view(game_state.camera, glm::value_ptr(view));
#pragma endregion

	platform::set_cursor_mode(state->pf_state.window,
	                          platform::cursor_mode::Hidden);

	game_state.player1.inp_handle = input::get_new_owner();
	game1::bind_inputs(game_state.player1.inp_handle, game_state.no_record);

	platform::set_cursor_pos(state->pf_state.window,
	                         (double)state->pf_state.window.width / 2,
	                         (double)state->pf_state.window.height / 2);
}

void update(MinE::engine_state_ *state)
{
	game1::game_state &game_state = m_gs(state);

	input::dirty_actions_t dirty_actions{};
	switch (temp::inp_state)
	{

	case temp::e_state::Playing:
	{
		dirty_actions = input::get_dirty_actions(game_state.player1.inp_handle);
	}
	break;

	case temp::e_state::Recording:
	{
		dirty_actions = input::get_dirty_actions(game_state.player1.inp_handle);
		temp::inp_record.push_back(dirty_actions);
	}
	break;

	case temp::e_state::Playback:
	{
		if (temp::frame == temp::inp_record.size())
		{
			LOG("No more inputs to play back, setting state to playing");
			temp::inp_state = temp::e_state::Playing;
			break;
		}

		dirty_actions = temp::inp_record[temp::frame++];
	}
	break;

	default:
	{
		LOG("Inp state not handled: " << (uint8_t)temp::inp_state);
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

		case (input::state_idx)game1::input_state::ToggleRecord:
		{
			// Start recording
			if (temp::inp_state == temp::e_state::Playing)
			{
				LOG("Started recording!");
				// Reset state
				temp::inp_record.clear();
				temp::frame = 0;
				// Change rec state
				temp::inp_state = temp::e_state::Recording;
			}
			// Stop recording
			else if (temp::inp_state == temp::e_state::Recording)
			{
				LOG("Stopped recording!");
				temp::inp_state = temp::e_state::Playing;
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
			if (temp::inp_state == temp::e_state::Playing)
			{
				LOG("Starting playback!");
				// Start recordin from first recorded frame
				temp::frame = 0;
				// Switch state
				temp::inp_state = temp::e_state::Playback;
			}
			// Stop playback
			else if (temp::inp_state == temp::e_state::Playback)
			{
				LOG("Stopping playback");
				// Switch state
				temp::inp_state = temp::e_state::Playback;
			}
			else
			{
				LOG("I'm not handling playback from recording");
			}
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
	platform::get_mouse_delta(mouse_delta.x, mouse_delta.y);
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

#pragma region logic
	// Static counter just for now
	// static constinit double counter{0};
	++game_state.counter;

	auto &scene = core::get_current_scene(state->scenes_state);

	auto comp_it{
		ecs::comp_begin<glm::mat4>(m_transform_storage(scene.entities))};

	const auto end_comp_it{
		ecs::comp_end<glm::mat4>(m_transform_storage(scene.entities))};

	for (; comp_it != end_comp_it; ++comp_it)
	{
		const float move =
			0.02f * sin(static_cast<float>(game_state.counter) * 0.025f);
		glm::vec3 comp_move =
			glm::inverse(comp_it.get()) * glm::vec4{0, move, 0, 0};
		comp_it.get() = glm::translate(comp_it.get(), comp_move);
	}

#pragma region logic
}

void render(MinE::engine_state_ *state)
{
	game1::game_state &game_state = m_gs(state);

	auto &scene = core::get_current_scene(state->scenes_state);

	glm::mat4 view = glm::inverse(game_state.player1.transform);
	renderer::upload_view(game_state.camera, glm::value_ptr(view));

	renderer::float_view model_view{
		.data = reinterpret_cast<float *>(
			m_transform_storage(scene.entities).components.buffer),
		.bytes = m_transform_storage(scene.entities).components.base,
	};
	renderer::set_model_matrices(model_view, scene.rend_data.model_matrices);

	renderer::command_view_ commands_view{
		reinterpret_cast<renderer::draw_command *>(
			m_mesh_storage(scene.entities).components.buffer),
		m_mesh_storage(scene.entities).components.base};
	renderer::set_draw_commands(commands_view, scene.rend_data.commands);

	renderer::set_texture_map_data(
		scene.rend_data.tex_map,
		m_texture_storage(scene.entities).components.base,
		reinterpret_cast<uint32_t *>(
			m_texture_storage(scene.entities).components.buffer));

	// Moved clear color and clear in here
	renderer::draw_scene(
		state->scenes_state.scenes.data[state->scenes_state.current.index]
			.rend_data);
}

void destroy(MinE::engine_state_ *) {}

void *create_copy_of_game_state(MinE::engine_state_ *state)
{
	LOG("Creating new game state");
	return new game1::game_state{m_gs(state)};
}

void destroy_game_state(MinE::engine_state_ *state)
{
	LOG("Destroying gs");
	delete &m_gs(state);
}

void move_game_state(void *dst, void *src)
{
	LOG("Move game state func");
	(*reinterpret_cast<game1::game_state *>(dst)) =
		(*reinterpret_cast<game1::game_state *>(src));

	// delete reinterpret_cast<game1::game_state *>(*src);
	// *src = nullptr;
	// (*reinterpret_cast<game1::game_state *>(dst)) =
	// 	(*reinterpret_cast<game1::game_state *>(src));
}

int main(int, char **)
{
	MinE::game_callbacks_ game_functions{};
	game_functions.f_move_user_state = &move_game_state;
	game_functions.f_create_new_user_state = &create_copy_of_game_state;
	game_functions.f_destroy_user_state = &destroy_game_state;
	game_functions.f_preloop = &preloop;
	game_functions.f_update = &update;
	game_functions.f_render = &render;
	game_functions.f_destroy = &destroy;

	game1::game_state game_state{};
	MinE::go(&game_functions, (void *)&game_state);
}

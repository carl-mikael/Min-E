#pragma once

#include "input/input.h"
#include "renderer/new_rend.h"
#include "renderer/renderer.h"

#include "glm/ext/matrix_float4x4.hpp"
#include "glm/fwd.hpp"

#include <cstdint>

#define m_gs(state) /*Get a ref to game_state */                               \
	(*static_cast<game1::game_state_ *>(state->user_state))

namespace MinE
{
struct engine_state_;
}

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

struct game_state_
{
	struct input_
	{
		enum class e_state : uint8_t
		{
			Playing,
			Recording,
			Playback,
		};

		e_state current_state = e_state::Playing;
		// This schuuucks, a vector for each frame, containings that frame's
		// inputs

		struct recording_
		{
			std::vector<input::dirty_actions_t> inputs;
			std::vector<game1::vec2d> mouse_deltas;
			uint32_t current_frame;
			uint32_t nr_of_frames;
		} recording;
	} *input; // keeping input state persistant between copies/engine state

	rend::world_ storages;
	uint32_t nr_of_unique_meshes;
	uint32_t nr_of_mesh_instances;
	renderer::shader_program reset_comp_prog;
	renderer::shader_program cull_comp_prog;
	renderer::shader_program effect_comp_prog;
	float tot_effect_time;
	float current_effect_time;
	uint32_t effect_base_vertex;
	uint32_t effect_vertices;

	player_ player1;
	renderer::camera_ camera;
	input::action_owner no_record;
	uint64_t counter;
	vec2d mouse_pos;
};

void preloop(MinE::engine_state_ *state) noexcept;

void update(MinE::engine_state_ *state) noexcept;

void render(MinE::engine_state_ *state) noexcept;

void destroy(MinE::engine_state_ *) noexcept;

void *create_copy_of_game_state(MinE::engine_state_ *state) noexcept;

void destroy_game_state(MinE::engine_state_ *state) noexcept;

void copy_game_state(void *dst, void *src) noexcept;

bool reload_logic() noexcept;

void run() noexcept;

} // namespace game1

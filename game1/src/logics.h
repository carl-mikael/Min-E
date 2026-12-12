#pragma once

#include "input/input.h"
#include "renderer/renderer.h"

#include "glm/ext/matrix_float4x4.hpp"
#include "glm/fwd.hpp"

#include <cstdint>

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

struct game_state
{
	player_ player1;
	renderer::camera_ camera;
	input::action_owner no_record;
	uint64_t counter;
};

extern "C"
{
	__declspec(dllexport) void preloop(MinE::engine_state_ *state) noexcept;

	__declspec(dllexport) void update(MinE::engine_state_ *state) noexcept;

	__declspec(dllexport) void render(MinE::engine_state_ *state) noexcept;

	__declspec(dllexport) void destroy(MinE::engine_state_ *) noexcept;

	__declspec(dllexport) void *
	create_copy_of_game_state(MinE::engine_state_ *state) noexcept;

	__declspec(dllexport) void
	destroy_game_state(MinE::engine_state_ *state) noexcept;

	__declspec(dllexport) void copy_game_state(void *dst, void *src) noexcept;

	__declspec(dllexport) void run() noexcept;
}

} // namespace game1

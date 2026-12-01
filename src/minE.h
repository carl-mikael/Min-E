#pragma once

#include "platform/platform.h"

namespace MinE
{
struct game_callbacks_;

struct engine_state_
{
	platform::tick_timer timer;
	platform::window_data window;
	game_callbacks_ *game_callbacks;
	void *user_state;
};

struct game_callbacks_
{
	void (*preloop_func)(engine_state_ *state);
	void (*update_func)(engine_state_ *state);
	void (*render_func)(engine_state_ *state);
	void (*destroy_func)(engine_state_ *state);
};

void go(game_callbacks_ *callbacks, void *user_state) noexcept;

} // namespace MinE

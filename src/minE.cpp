#include "minE.h"
#include "input/new_input.h"
#include "macros.h"

#include <GLFW/glfw3.h>
#include <cassert>
#include <glad/glad.h>
#include <glm/glm.hpp>

namespace
{
void engine_destroy(MinE::engine_state_ &state) noexcept
{
	// Destroy
	state.game_callbacks->destroy_func(&state);
	platform::terminate();
}

void engine_update(MinE::engine_state_ &state) noexcept
{
	while (platform::update(state.window, state.timer))
	{
		// Update
		state.game_callbacks->update_func(&state);

		// Render
		state.game_callbacks->render_func(&state);
	}
}
} // namespace

void MinE::go(game_callbacks_ *callbacks, void *user_state) noexcept
{
	engine_state_ state{platform::tick_timer{}, platform::window_data{},
	                    callbacks, user_state};

	CHECK(platform::init(800, 600, state.window, new_input::key_callback),
	      "Platform init failed");

	state.game_callbacks->preloop_func(&state);
	engine_update(state);
	engine_destroy(state);
}

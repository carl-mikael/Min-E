#include "minE.h"
#include "input/new_input.h"
#include "macros.h"

#ifdef EDITOR
#include "editor/editor.h"
#endif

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
#ifdef EDITOR
		if (((editor::editor_state_ *)state.E_editor_state)->is_playing)
		{
#endif
			state.game_callbacks->update_func(&state);
#ifdef EDITOR
		}

		// Always update editor. It handles playing vs not playing
		// Should be after events are pulled
		editor::update(&state);
#endif
		// Render
		state.game_callbacks->render_func(&state);

#ifdef EDITOR
		// End should be after your rendering and before swapping buffers.
		editor::update_end(&state);
#endif
	}
}
} // namespace

void MinE::go(game_callbacks_ *callbacks, void *user_state) noexcept
{
#ifdef EDITOR
	editor::editor_state_ editor_state{};
#endif

	engine_state_ state{platform::tick_timer{}, platform::window_data{},
	                    callbacks,
	                    user_state
#ifdef EDITOR
	                    // Include editor state when building with editor
	                    ,
	                    (void *)&editor_state
#endif
	};

	CHECK(platform::init(800, 600, state.window, new_input::key_callback),
	      "Platform init failed");

	LOG("Preloop");
	state.game_callbacks->preloop_func(&state);

#ifdef EDITOR
	LOG("Init Editor");
	new_input::action_owner editor = new_input::get_new_owner();
	((editor::editor_state_ *)state.E_editor_state)->inp_owner = &editor;
	editor::init(&state);
#endif

	LOG("Start loop");
	engine_update(state);

#ifdef EDITOR
	editor::terminate();
#endif

	engine_destroy(state);
}

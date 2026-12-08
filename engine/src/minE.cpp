#include "minE.h"
#include "assetManager.h"
#include "core/sceneFace.h"
#include "input/input.h"
#include "macros.h"
#include "minE/aah.h"
#include "renderer/renderer.h"

#ifdef EDITOR
#include "../../editor/src/editor.h"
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
		// Only check/do hot reload in editor build
#ifdef EDITOR
		MinE::reload_dirty_shaders(state.rend_state.shader_data);
		MinE::reload_dirty_objs(&state);
		MinE::reload_dirty_textures(&state);
#endif

		// If editor, only update game when playing is true
#ifdef EDITOR
		if (((editor::editor_state_ *)state.E_editor_state)->is_playing)
		{
			state.game_callbacks->update_func(&state);
		}
#else
		// If not editor, always update game
		state.game_callbacks->update_func(&state);
#endif

#ifdef EDITOR
		// Always update editor. It handles playing vs not playing
		// Should be after events are pulled
		editor::update(&state);
#endif
		// Always Render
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

	am::am_state_ am_state{};
	engine_state_ state{platform::tick_timer{},
	                    platform::window_data{},

	                    &am_state,
	                    renderer::state_{},
	                    core::scenes_{},

	                    callbacks,
	                    user_state
#ifdef EDITOR
	                    // Include editor state when building with editor
	                    ,
	                    (void *)&editor_state
#endif
	};

	CHECK(platform::init(800, 600, state.window, input::key_callback),
	      "Platform init failed");

	MinE::init_render_state(state.rend_state);

	LOG("Preloop");
	state.game_callbacks->preloop_func(&state);

#ifdef EDITOR
	LOG("Init Editor");
	input::action_owner editor = input::get_new_owner();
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

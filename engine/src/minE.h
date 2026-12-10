#pragma once

#include "core/sceneFace.h"
#include "platform/platform.h"
#include "renderer/renderer.h"

namespace am
{
struct am_state_;
}

namespace editor
{
struct editor_state_;
}

namespace MinE
{
struct game_callbacks_;

struct engine_state_
{
	platform::state_ pf_state;

	// Would be nice if this wasn't a pointer but it's using so many vectors in
	// the header file. Maybe forward declare the structs, create my own unique
	// pointer, and use that instead?
	am::am_state_ *am_state;
	renderer::state_ rend_state;
	core::scenes_ scenes_state;

	engine_state_ *saved_state;

	game_callbacks_ *game_callbacks;
	void *user_state;
#ifdef EDITOR
	// Variable only when compiled with EDITOR
	editor::editor_state_ *E_editor_state;
#endif
};

struct game_callbacks_
{
	// [[nodiscard]]
	// void *(*move_user_state_func)(engine_state_ *state);
	[[nodiscard]]
	void *(*user_state_copy_func)(engine_state_ *state);
	void (*destroy_user_state_func)(engine_state_ *state);
	void (*preloop_func)(engine_state_ *state);
	void (*update_func)(engine_state_ *state);
	void (*render_func)(engine_state_ *state);
	void (*destroy_func)(engine_state_ *state);
};

void go(game_callbacks_ *callbacks, void *user_state) noexcept;

} // namespace MinE

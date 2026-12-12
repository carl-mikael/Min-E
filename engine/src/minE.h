#pragma once

#include "assetManager.h"
#include "core/sceneFace.h"
#include "platform/platform.h"
#include "renderer/renderer.h"

namespace editor
{
struct editor_state_;
}

namespace MinE
{
struct game_callbacks_;

struct save_state_
{
	engine_state_ *state;
	bool alive;
};

struct engine_state_
{
	platform::state_ pf_state{};
	am::am_state_ am_state{};
	renderer::state_ rend_state{};
	core::scenes_ scenes_state{};

	save_state_ save_state{};

	game_callbacks_ *game_callbacks{};
	void *user_state = nullptr;
#ifdef EDITOR
	// Variable only when compiled with EDITOR
	editor::editor_state_ *E_editor_state = nullptr;
#endif
};

struct game_callbacks_
{
	void (*f_copy_user_state)(void *dst, void *src) noexcept;
	void *(*f_create_new_user_state)(engine_state_ *state) noexcept;
	void (*f_destroy_user_state)(engine_state_ *state) noexcept;
	void (*f_preloop)(engine_state_ *state) noexcept;
	void (*f_update)(engine_state_ *state) noexcept;
	void (*f_render)(engine_state_ *state) noexcept;
	void (*f_destroy)(engine_state_ *state) noexcept;
};

void go(game_callbacks_ *callbacks, void *user_state) noexcept;

} // namespace MinE

#pragma once

#include "core/sceneFace.h"
#include "platform/platform.h"
#include "renderer/renderer.h"

namespace am
{
struct am_state_;
}

namespace MinE
{
struct game_callbacks_;

// If this is annoying you could store pointer in engine_state_ and create it in
// go, like with am_state_. Prob better...
// struct opaque_ecs_storage
// {
// 	// ecs::storage
// 	alignas(8) unsigned char mem[48];
// };

// struct entity_state_
// {
// 	size_t capacity;
// 	size_t count;
// 	opaque_ecs_storage transform_storage;
// 	opaque_ecs_storage mesh_storage;
// 	opaque_ecs_storage texture_storage;
// };

struct engine_state_
{
	platform::tick_timer timer;
	platform::window_data window;

	am::am_state_ *am_state;
	renderer::state_ rend_state;
	core::scenes_ scenes_state;

	game_callbacks_ *game_callbacks;
	void *user_state;
#ifdef EDITOR
	// Variable only when compiled with EDITOR
	void *E_editor_state;
#endif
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

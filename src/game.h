#pragma once

#include "platform/platform.h"

namespace game
{

struct state
{
	platform::tick_timer timer{};
	platform::window_data window{};
	void *user_data;
};

// Read stuff from disk. Create and set shader. Set camera.
void preloop(state &s);
// Update Logic.
void update(state &s);
// Draw stuff.
void render(state &s);
// Clean up.
void destroy(state &s);

} // namespace game

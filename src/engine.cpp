#pragma once
#include "game.h"
#include "input/new_input.h"
#include "macros.h"
#include "platform/platform.h"

#include <GLFW/glfw3.h>
#include <cassert>
#include <glad/glad.h>
#include <glm/glm.hpp>

void engine_destroy()
{
	// Destroy
	platform::terminate();
};

void engine_update(game::state &state)
{
	while (platform::update(state.window, state.timer))
	{
		// Update
		game::update(state);

		// Render
		game::render(state);
	}
}

void run()
{
	game::state state{};
	CHECK(platform::init(800, 600, state.window, new_input::key_callback),
	      "Platform init failed");

	game::preloop(state);

	engine_update(state);
	engine_destroy();
}

int main(int, char **) { run(); }

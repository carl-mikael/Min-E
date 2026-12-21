#include "game2.h"

#include "core/sceneFace.h"
#include "minE.h"
#include "renderer/renderer.h"

#include <cassert>
#include <glm/glm.hpp>
#include <vector>
#include <windows.h>

void game2::preloop(MinE::engine_state_ *state) noexcept
{
	game_state_ &game_state = m_gs(state);

	const char *models[]{
		"asset/model/cube.obj",
		"asset/model/tree.obj",
		"asset/model/StoneGolem.obj",

	};

	const char *textures[]{
		"asset/model/plank.jpg",
		"asset/model/bamboo.jpg",
		"asset/model/panel.jpg",
	};

	core::upload_assets(state, models, std::size(models), textures,
	                    std::size(textures));
}

void game2::update(MinE::engine_state_ *state) noexcept {}

void game2::render(MinE::engine_state_ *state) noexcept
{
	game_state_ &game_state = m_gs(state);

	core::scene_ scene{};
	core::get_current_scene(state->scenes_state, scene);
	renderer::draw_scene(scene.rend_data);
}

void game2::destroy(MinE::engine_state_ *) noexcept {}

void *game2::create_copy_of_game_state(MinE::engine_state_ *state) noexcept
{
	return new game_state_{};
}

void game2::destroy_game_state(MinE::engine_state_ *state) noexcept
{
	delete static_cast<game2::game_state_ *>(state->user_state);
}

void game2::copy_game_state(void *dst, void *src) noexcept
{
	*static_cast<game2::game_state_ *>(dst) =
		*static_cast<game2::game_state_ *>(src);
}

void game2::run() noexcept
{
	MinE::game_callbacks_ game_functions{};
	game_functions.f_copy_user_state = &game2::copy_game_state;
	game_functions.f_create_new_user_state = &game2::create_copy_of_game_state;
	game_functions.f_destroy_user_state = &game2::destroy_game_state;
	game_functions.f_preloop = &game2::preloop;
	game_functions.f_update = &game2::update;
	game_functions.f_render = &game2::render;
	game_functions.f_destroy = &game2::destroy;

	game2::game_state_ game_state{};
	MinE::go(&game_functions, (void *)&game_state);
}

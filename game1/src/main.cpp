#pragma once

#include "logics.h"

int main(int, char **)
{
	//   	MinE::game_callbacks_ game_functions{};
	// game_functions.f_copy_user_state = &game1::copy_game_state;
	// game_functions.f_create_new_user_state =
	// &game1::create_copy_of_game_state; game_functions.f_destroy_user_state =
	// &game1::destroy_game_state; game_functions.f_preloop = &game1::preloop;
	// game_functions.f_update = &game1::update;
	// game_functions.f_render = &game1::render;
	// game_functions.f_destroy = &game1::destroy;

	// game1::game_state game_state{};
	// MinE::go(&game_functions, (void *)&game_state);
	game1::run();
}

#pragma once

#include "input/input.h"

#include <cstdint>

#define m_gs(state) /*Get a ref to game_state */                               \
	(*static_cast<game2::game_state_ *>(state->user_state))

namespace MinE
{
struct engine_state_;
}

namespace game2
{

struct game_state_
{
};

void preloop(MinE::engine_state_ *state) noexcept;

void update(MinE::engine_state_ *state) noexcept;

void render(MinE::engine_state_ *state) noexcept;

void destroy(MinE::engine_state_ *) noexcept;

void *create_copy_of_game_state(MinE::engine_state_ *state) noexcept;

void destroy_game_state(MinE::engine_state_ *state) noexcept;

void copy_game_state(void *dst, void *src) noexcept;

void run() noexcept;

} // namespace game2

#pragma once

#include <cstdint>
struct opaque_entity
{
	// ecs::entity
	alignas(4) unsigned char mem[4];
};

namespace new_input
{
struct action_owner;
}

namespace MinE
{
struct engine_state_;
}

namespace editor
{

struct editor_state_
{
	bool is_playing;
	bool is_line_mode;
	opaque_entity selected;
	int32_t current_mesh_idx;
	int32_t current_texture_idx;
	// Record game mouse pos so the game doesn't get a delta when switching back
	// into it from editor mode
	struct mouse_pos_
	{
		double x, y;
	} game_mouse_pos, mouse_pos;
	new_input::action_owner *inp_owner;
};

void init(MinE::engine_state_ *state) noexcept;

void update(MinE::engine_state_ *state) noexcept;
void update_end(MinE::engine_state_ *state) noexcept;
void terminate() noexcept;

} // namespace editor

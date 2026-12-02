#pragma once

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
	new_input::action_owner *inp_owner;
};

void init(MinE::engine_state_ *state) noexcept;

void update(MinE::engine_state_ *state) noexcept;
void update_end(MinE::engine_state_ *state) noexcept;
void terminate() noexcept;

} // namespace editor

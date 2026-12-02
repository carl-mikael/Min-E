#include "bindInputs.h"
#include "../input/new_input.h"

using namespace new_input;

enum class input_state : uint8_t
{
	Quit = 20,
	ToggleSplitScreen,
	ToggleLineMode,
	MightyAction,
	Change,
	ToggleCursor,
};

void editor::bind_inputs(new_input::action_owner *editor_p) noexcept
{
	auto &editor = *editor_p;

	// --- Admin
	meta_key close{editor, (key_state_t)key_state::Pressed,
	               (state_idx)input_state::Quit, action_effect::Toggle,
	               key_state::Up};

	meta_key toggle_split_screen{editor, (key_state_t)key_state::Pressed,
	                             (state_idx)input_state::ToggleSplitScreen,
	                             action_effect::Toggle, key_state::Up};

	meta_key toggle_line_mode{editor, (key_state_t)key_state::Pressed,
	                          (state_idx)input_state::ToggleLineMode,
	                          action_effect::Toggle, key_state::Up};

	meta_key mighty_action{editor, (key_state_t)key_state::Pressed,
	                       (state_idx)input_state::MightyAction,
	                       action_effect::Toggle, key_state::Up};

	meta_key change{editor, (key_state_t)key_state::Pressed,
	                (state_idx)input_state::Change, action_effect::Toggle,
	                key_state::Up};

	meta_key toggle_cursor{editor, (key_state_t)key_state::Pressed,
	                       (state_idx)input_state::ToggleCursor,
	                       action_effect::Toggle, key_state::Up};
	// --- Admin end

	// --- Admin
	bind(key::ESC, close);
	bind(key::Space, toggle_split_screen);
	bind(key::F, toggle_line_mode);
	bind(key::M, mighty_action);
	bind(key::L, change);
	bind(key::T, toggle_cursor);
	// --- Admin end
}

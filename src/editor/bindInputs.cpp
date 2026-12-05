#include "bindInputs.h"
#include "../input/new_input.h"

using namespace new_input;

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

	meta_key toggle_scene{editor, (key_state_t)key_state::Pressed,
	                      (state_idx)input_state::ToggleScene,
	                      action_effect::Toggle, key_state::Up};

	meta_key set_first_scene{editor, (key_state_t)key_state::Pressed,
	                         (state_idx)input_state::FirstScene,
	                         action_effect::Toggle, key_state::Up};

	meta_key set_second_scene{editor, (key_state_t)key_state::Pressed,
	                          (state_idx)input_state::SecondScene,
	                          action_effect::Toggle, key_state::Up};

	meta_key add_entity{editor, (key_state_t)key_state::Pressed,
	                    (state_idx)input_state::AddEntity,
	                    action_effect::Toggle, key_state::Up};

	meta_key remove_entity{editor, (key_state_t)key_state::Pressed,
	                       (state_idx)input_state::RemoveEntity,
	                       action_effect::Toggle, key_state::Up};

	// Scroll entity begin
	meta_key next_entity{editor, (key_state_t)key_state::PressedAndReleased,
	                     (state_idx)input_state::ScrollEntity,
	                     action_effect::Positive, key_state::Up};
	meta_key prev_entity{editor, (key_state_t)key_state::PressedAndReleased,
	                     (state_idx)input_state::ScrollEntity,
	                     action_effect::Negative, key_state::Up};
	// Scroll entity end

	// Scroll comp begin
	meta_key next_comp{editor, (key_state_t)key_state::PressedAndReleased,
	                   (state_idx)input_state::ScrollComp,
	                   action_effect::Positive, key_state::Up};
	meta_key prev_comp{editor, (key_state_t)key_state::PressedAndReleased,
	                   (state_idx)input_state::ScrollComp,
	                   action_effect::Negative, key_state::Up};
	// Scroll comp end
	// --- Admin end

	// --- Admin
	bind(key::ESC, close);
	bind(key::Space, toggle_split_screen);
	bind(key::F, toggle_line_mode);
	bind(key::M, mighty_action);
	bind(key::L, change);
	bind(key::T, toggle_cursor);
	bind(key::Tab, toggle_scene);
	bind(key::One, set_first_scene);
	bind(key::Two, set_second_scene);
	bind(key::Enter, add_entity);
	bind(key::Back, remove_entity);
	bind(key::Up, prev_entity);
	bind(key::Down, next_entity);
	bind(key::Left, prev_comp);
	bind(key::Right, next_comp);
	// --- Admin end
}

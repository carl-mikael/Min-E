#include "gInput.h"

void game1::bind_inputs(input::action_owner player1,
                        input::action_owner no_record) noexcept
{ // Scope where I'm using input namespace for temp stuff
	using namespace input;

	// Key, When it should be marked as changed, State, Effect, initial
	// state
	// --- Player 1
	meta_key forward{player1, (key_state_t)key_state::PressedAndReleased,
	                 (state_idx)input_state::YAxis, action_effect::Negative,
	                 key_state::Up};
	meta_key backward{player1, (key_state_t)key_state::PressedAndReleased,
	                  (state_idx)input_state::YAxis, action_effect::Positive,
	                  key_state::Up};
	meta_key right{player1, (key_state_t)key_state::PressedAndReleased,
	               (state_idx)input_state::XAxis, action_effect::Positive,
	               key_state::Up};
	meta_key left{player1, (key_state_t)key_state::PressedAndReleased,
	              (state_idx)input_state::XAxis, action_effect::Negative,
	              key_state::Up};

	bind(key::W, forward);
	bind(key::S, backward);
	bind(key::D, right);
	bind(key::A, left);
	// --- Player1 end

	// Don't record
	meta_key toggle_playback{no_record, (key_state_t)key_state::Pressed,
	                         (state_idx)input_state::TogglePlayback,
	                         action_effect::Toggle, key_state::Up};
	bind(key::G, toggle_playback);

	meta_key toggle_record{no_record, (key_state_t)key_state::Pressed,
	                       (state_idx)input_state::ToggleRecord,
	                       action_effect::Toggle, key_state::Up};
	bind(key::Y, toggle_record);

	meta_key hot_reload_logic{no_record, (key_state_t)key_state::Pressed,
	                          (state_idx)input_state::HotReloadLogic,
	                          action_effect::Toggle, key_state::Up};
	bind(key::P, hot_reload_logic);

	meta_key exit{no_record, (key_state_t)key_state::Pressed,
	              (state_idx)input_state::Exit, action_effect::Toggle,
	              key_state::Up};
	bind(key::ESC, exit);
}

#include "bindInput.h"

void game1::bind_inputs(new_input::action_owner player1) noexcept
{
	{ // Scope where I'm using new_input namespace for temp stuff
		using namespace new_input;

		// Key, When it should be marked as changed, State, Effect, initial
		// state
		// --- Player 1
		meta_key forward{player1, (key_state_t)key_state::PressedAndReleased,
		                 (state_idx)input_state::YAxis, action_effect::Negative,
		                 key_state::Up};
		meta_key backward{player1, (key_state_t)key_state::PressedAndReleased,
		                  (state_idx)input_state::YAxis,
		                  action_effect::Positive, key_state::Up};
		meta_key right{player1, (key_state_t)key_state::PressedAndReleased,
		               (state_idx)input_state::XAxis, action_effect::Positive,
		               key_state::Up};
		meta_key left{player1, (key_state_t)key_state::PressedAndReleased,
		              (state_idx)input_state::XAxis, action_effect::Negative,
		              key_state::Up};
		// --- Player1 end

		// --- Player1
		bind(key::W, forward);
		bind(key::S, backward);
		bind(key::D, right);
		bind(key::A, left);
		// --- Player1 end
	}
}

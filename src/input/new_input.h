#pragma once

#include <cstdint>
#include <unordered_map>

namespace new_input
{
    enum class key : uint32_t
    {
        W,
        S,
        A,
        D,
    };

enum class key_state : uint8_t
{
	None,
	Pressed,
	Repeated,
	Released,
};

enum class action_effect : int8_t
{
    None,
    Positive = 1,
    Negative = -1,
};

enum class action_state : uint8_t
{
	None,
	Activated,
	Repeated,
	Stopped,
};

// User should create: enum class action : uint32_t
struct action_slot
{
	uint32_t slot_mask;
};

// Which key should trigger which action, when, and what state is the key bound
// key in
struct action_binding
{
	// Which action. Allows for 32 unique actions
	action_slot action;

	// Which state is the key currently in
	key_state state;

	// Which new state(s) should effect the action.
	key_state filter;

	// How should this binding effect the action's value?
	action_effect effect;
};

enum class action_type : uint8_t
{
	None,
	Single,
	Pair,
};

struct action
{
	// What state is the action in?
	action_state state;

	// Is this a single action, is it a pair aka has an inverse?
	action_type type;

	// What's the value of this action? I.e. -1 when 'A' is preseed and +1 when 'D' is preseed
	int32_t value;
};

// void add_binding(key k, action_binding binding) noexcept
// {
//     key_map.insert(k, binding);
// }

// void add_action_pair(action_slot a, action_slot b) noexcept
// {
//     actions[a].type = action_type::Pair;
//     actions[b].type = action_type::Pair;
//     pairs[a] = actions[b];
//     pairs[b] = actions[a];
// }

// // Multiple keys can lead to the same action slot
// std::unordered_map<key, action_binding> key_map;

// // Action A is stored in actions[A::slot_mask]
// action actions[sizeof(action_slot::slot_mask)];

// // Action A could have the type of pair.
// // A's pair, lets say Action B, would be stored in pairs[A::slot_mask]
// action pairs[sizeof(action_slot::slot_mask)];

// // Which actions has changed state?
// decltype(action_slot::slot_mask) dirty_mask;

// AAAGAHH. @TODO: Forward and Backward should use two different action slots, but work on the same input state.
// new_input::action_binding forward{(action_slot_t)input_action::YAxis, new_input::key_state::None, new_input::key_state::Pressed, new_input::action_effect::Positive};
// new_input::action_binding backward{(action_slot_t)input_action::YAxis, new_input::key_state::None, new_input::key_state::Pressed, new_input::action_effect::Negative};

} // namespace new_input

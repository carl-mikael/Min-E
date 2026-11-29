#pragma once

#include <cstdint>
#include <unordered_set>

namespace new_input
{

using key_t = uint32_t;
enum class key : key_t
{
	None,
	W,
	S,
	A,
	D,
	ESC,
	Up,
};

using key_state_t = uint8_t;
enum class key_state : key_state_t
{
	None = 0,
	Pressed = 1 << 0,
	Down = 1 << 1,
	Released = 1 << 2,
	Up = 1 << 3,
};

enum class action_effect : int8_t
{
	None,
	Positive = 1,
	Negative = -1,
	Toggle,
};

// User should create: enum class action for actions 0-31
struct action_slot
{
	uint32_t slot_mask;
};

using slot_t = decltype(action_slot::slot_mask);

struct action_owner
{
	uint32_t id;
};

// For the user to handle
struct action_data
{
	slot_t action;
	int32_t value;

	bool operator==(const action_data &other) const noexcept
	{
		return action == other.action;
	}
};

struct action_data_hashser
{
	size_t operator()(const action_data &ad) const
	{
		return std::hash<int>()(ad.action) ^ (std::hash<int>()(ad.value) << 1);
	}
};

using dirty_actions_t = std::unordered_set<action_data, action_data_hashser>;

// Many keys -> one meta_key
// Many meta_key -> one action/state
struct meta_key
{
	// Who owns the meta_key?
	action_owner owner;

	// Which new state(s) should effect the action.
	key_state_t filter;

	// Which State to effect?
	slot_t action;

	// How should this binding effect the action's value?
	action_effect effect;

	// Which state is the binding currently in. Not for user
	key_state state;
};

void bind(key k, meta_key b) noexcept;

void key_callback(key k, key_state new_state) noexcept;

dirty_actions_t get_dirty_actions(action_owner owner) noexcept;

action_owner get_new_owner() noexcept;

bool is_dirty(slot_t action) noexcept;

} // namespace new_input

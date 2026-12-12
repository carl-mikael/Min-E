#pragma once

#include <cstdint>
#include <unordered_set>

namespace input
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
	Down,
	Left,
	Right,
	Space,
	F,
	M,
	L,
	T,
	Tab,
	One,
	Two,
	Enter,
	Back,
	H,
	J,
	K,
	V,
	Tilde,
	R,
	G,
	Y,
	E,
	N,
	P,
};

using key_state_t = uint8_t;
enum class key_state : key_state_t
{
	None = 0,
	Pressed = 1 << 0,
	Down = 1 << 1,
	Released = 1 << 2,
	Up = 1 << 3,
	PressedAndReleased = Pressed | Released,
};

enum class action_effect : int8_t
{
	None,
	Positive = 1,
	Negative = -1,
	Toggle,
};

// Which state the binding should work on.
// The 0 to nr of bits -1 is allowed. 0 to 31 for uint32_t.
using state_idx = uint64_t;

struct action_owner
{
	uint32_t id;
};

// For the user to handle
struct action_data
{
	state_idx action;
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
		// From AI
		const size_t hash_scramble_const = 0x9E3779B97F4A7C15ull;
		size_t hash = ad.action * hash_scramble_const;
		hash ^= ad.value;
		hash *= hash_scramble_const;
		return hash ^ (hash >> 32);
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
	state_idx action;

	// How should this binding effect the action's value?
	action_effect effect;

	// Which state is the binding currently in. Not for user
	key_state state;
};

void bind(key k, meta_key b) noexcept;

// Use this
void key_callback(int32_t key, int32_t new_state) noexcept;

// Exposed for testing
void process_callback(key k, key_state new_state) noexcept;

dirty_actions_t get_dirty_actions(action_owner owner) noexcept;

action_owner get_new_owner() noexcept;

bool is_dirty(state_idx action) noexcept;

} // namespace input

#include "input.h"
#include "../macros.h"

#include <GLFW/glfw3.h>
#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace
{

using namespace input;

using meta_key_hash = size_t;

// Per key customization
struct key_data
{
	// Which meta_key is this key connected to
	meta_key_hash meta_key_id;

	// Which state is the key currently in
	key_state state;
};

// @TODO: Rename to like input_state
struct action
{
	// What's the value of this action? I.e. -1 when 'A' is preseed and +1 when
	// 'D' is preseed
	int32_t value;
};

// Not really used right now. Saves key state
std::unordered_map<key, key_data> h_keys{};
// meta_key id to meta_key. Because different 'key's can be bound to the same
// meta_key. Like 'W', and 'Up'.
std::unordered_map<meta_key_hash, meta_key> h_bindings{};
// The values of each action/state slot
constinit action h_actions[sizeof(state_idx) * 8] = {{0}};
// Map of owner -> dirty actions/states
std::unordered_map<state_idx, state_idx> h_owner_to_dirt_actions{};
constinit uint32_t h_owner_counter{0};

constexpr void translate_glfw_codes(const int32_t glfw_key,
                                    const int32_t glfw_state, key &out_key,
                                    key_state &out_state) noexcept
{
	// Key
	switch (glfw_key)
	{
	case GLFW_KEY_W:
	{
		out_key = key::W;
	}
	break;

	case GLFW_KEY_A:
	{
		out_key = key::A;
	}
	break;

	case GLFW_KEY_S:
	{
		out_key = key::S;
	}
	break;

	case GLFW_KEY_D:
	{
		out_key = key::D;
	}
	break;

	case GLFW_KEY_UP:
	{
		out_key = key::Up;
	}
	break;

	case GLFW_KEY_DOWN:
	{
		out_key = key::Down;
	}
	break;

	case GLFW_KEY_LEFT:
	{
		out_key = key::Left;
	}
	break;

	case GLFW_KEY_RIGHT:
	{
		out_key = key::Right;
	}
	break;

	case GLFW_KEY_SPACE:
	{
		out_key = key::Space;
	}
	break;

	case GLFW_KEY_ESCAPE:
	{
		out_key = key::ESC;
	}
	break;

	case GLFW_KEY_F:
	{
		out_key = key::F;
	}
	break;

	case GLFW_KEY_M:
	{
		out_key = key::M;
	}
	break;

	case GLFW_KEY_L:
	{
		out_key = key::L;
	}
	break;

	case GLFW_KEY_T:
	{
		out_key = key::T;
	}
	break;

	case GLFW_KEY_TAB:
	{
		out_key = key::Tab;
	}
	break;

	case GLFW_KEY_1:
	{
		out_key = key::One;
	}
	break;

	case GLFW_KEY_2:
	{
		out_key = key::Two;
	}
	break;

	case GLFW_KEY_ENTER:
	{
		out_key = key::Enter;
	}
	break;

	case GLFW_KEY_BACKSPACE:
	{
		out_key = key::Back;
	}
	break;

	case GLFW_KEY_H:
	{
		out_key = key::H;
	}
	break;

	case GLFW_KEY_J:
	{
		out_key = key::J;
	}
	break;

	case GLFW_KEY_K:
	{
		out_key = key::K;
	}
	break;

	case GLFW_KEY_V:
	{
		out_key = key::V;
	}
	break;

	case GLFW_KEY_GRAVE_ACCENT:
	{
		out_key = key::Tilde;
	}
	break;

	case GLFW_KEY_R:
	{
		out_key = key::R;
	}
	break;

	case GLFW_KEY_G:
	{
		out_key = key::G;
	}
	break;

	case GLFW_KEY_Y:
	{
		out_key = key::Y;
	}
	break;

	case GLFW_KEY_E:
	{
		out_key = key::E;
	}
	break;

	case GLFW_KEY_N:
	{
		out_key = key::N;
	}
	break;

	case GLFW_KEY_P:
	{
		out_key = key::P;
	}
	break;

	default:
	{
		// GOODERT((false), "Missing translation for glfw key: " << glfw_key);
		LOG("Missing translation for glfw key: " << glfw_key);
	}
	break;
	}

	// Key state
	switch (glfw_state)
	{
	case GLFW_PRESS:
	{
		out_state = key_state::Pressed;
	}
	break;

	case GLFW_REPEAT:
	{
		out_state = key_state::Down;
	}
	break;

	case GLFW_RELEASE:
	{
		out_state = key_state::Released;
	}
	break;

	default:
	{
		GOODERT((false), "State not implemented/translate: " << glfw_state);
	}
	break;
	}
}

inline void set_bit(state_idx &bits, state_idx inp_state) noexcept
{
	bits |= (state_idx{1} << inp_state);
}

inline meta_key_hash get_hash(meta_key binding) noexcept
{
	// From AI
	const size_t hash_scramble_const = 0x9E3779B97F4A7C15ull;
	size_t hash = binding.action * hash_scramble_const;
	hash ^= (int32_t)binding.effect;
	hash *= hash_scramble_const;
	return hash ^ (hash >> 32);
}

bool legal_state_change(key_state current, key_state new_state) noexcept
{
	if (current == key_state::Pressed || current == key_state::Down)
	{
		if (new_state == key_state::Released || new_state == key_state::Down)
		{
			return true;
		}
	}

	if (current == key_state::Released || current == key_state::Up)
	{
		if (new_state == key_state::Pressed || new_state == key_state::Up)
		{
			return true;
		}
	}

	return false;
}

void process_data(key_data kd) noexcept
{
	GOODERT((h_bindings.contains(kd.meta_key_id)), "Binding doesn't exist");

	meta_key &b = h_bindings[kd.meta_key_id];
	if (!legal_state_change(b.state, kd.state))
	{
		// This should happend, and is a branch we want.
		// It happens when multiple keys are bound to the same thing
		return;
	}

	// Update state
	b.state = kd.state;

	// Should new state effect state/action?
	const bool should_effect =
		(((key_state_t)b.filter & (key_state_t)kd.state) != 0);
	if (!should_effect)
	{
		// This is fine, and should happen.
		// I.e when 'W' goes from 'Pressed' to 'Down'. We don't care about that
		// change and doesn't handle it.
		return;
	}

	action &a = h_actions[b.action];

	switch (b.effect)
	{
	case action_effect::Positive:
	{
		a.value += (b.state == key_state::Pressed) ? 1 : -1;
	}
	break;

	case action_effect::Negative:
	{
		a.value -= (b.state == key_state::Pressed) ? 1 : -1;
	}
	break;

	case action_effect::Toggle:
	{
		a.value = (decltype(action::value))(!((bool)a.value));
	}
	break;

	default:
	{
		LOG("Effect not implemented");
	}
	break;
	}

	// Mark action/binding as dirty
	// owner_to_dirt_actions[b.owner.id] |= (get_bit(b.action));
	set_bit(h_owner_to_dirt_actions[b.owner.id], b.action);
}

} // namespace

void input::bind(key k, meta_key b) noexcept
{
	CHECK((b.action >= 0 && b.action < (state_idx)std::size(h_actions)),
	      "Action is out of bounds you tried: " << b.action);

	key_data kd{};
	kd.meta_key_id = get_hash(b);

	h_keys[k] = kd;

	if (!h_bindings.contains(kd.meta_key_id))
	{
		h_bindings[kd.meta_key_id] = b;
	}

	if (!h_owner_to_dirt_actions.contains(b.owner.id))
	{
		h_owner_to_dirt_actions[b.owner.id] = 0;
	}
}

void input::key_callback(int32_t glfw_key, int32_t glfw_new_state) noexcept
{
	key k{};
	key_state new_state{};
	translate_glfw_codes(glfw_key, glfw_new_state, k, new_state);
	process_callback(k, new_state);
}

void input::process_callback(key k, key_state new_state) noexcept
{
	if (!h_keys.contains(k))
	{
		LOG("Key isn't bound: " << (key_t)k);
		return;
	}

	key_data &kd = h_keys[k];
	kd.state = new_state;
	process_data(kd);
}

dirty_actions_t input::get_dirty_actions(action_owner owner) noexcept
{
	state_idx dirty_mask = h_owner_to_dirt_actions[owner.id];
	dirty_actions_t dirty_actions{};

	for (size_t i{0}; i < (sizeof(state_idx) * 8); ++i)
	{
		const bool dirt_action = (dirty_mask & (state_idx{1} << i)) != 0;
		if (!dirt_action)
		{
			continue;
		}

		// Action 0 is reserved
		action_data ad{(state_idx)i, h_actions[i].value};
		dirty_actions.insert(ad);
	}

	// Clear dirty flags
	h_owner_to_dirt_actions[owner.id] = 0;

	return dirty_actions;
}

action_owner input::get_new_owner() noexcept
{
	// Leaving 0 free.
	return {++h_owner_counter};
}

bool input::is_dirty(state_idx action) noexcept
{
	for (const auto &pair : h_owner_to_dirt_actions)
	{
		if ((pair.second & (state_idx{1} << action)) != 0)
		{
			return true;
		}
	}

	return false;
}

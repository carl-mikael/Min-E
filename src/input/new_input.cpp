#include "new_input.h"
#include "../macros.h"

#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace
{
using namespace new_input;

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
std::unordered_map<key, key_data> keys{};
// meta_key id to meta_key. Because different 'key's can be bound to the same
// meta_key. Like 'W', and 'Up'.
std::unordered_map<meta_key_hash, meta_key> bindings{};
// The values of each action/state slot
constinit action actions[sizeof(slot_t) * 8] = {{0}};
// Map of owner -> dirty actions/states
std::unordered_map<decltype(action_owner::id), slot_t> owner_to_dirt_actions{};
constinit uint32_t owner_counter{0};

inline constexpr slot_t set_bit(slot_t &bits,
                                decltype(action_slot::slot_mask) slot) noexcept
{
	return bits |= (1 << slot);
}

inline meta_key_hash get_hash(meta_key binding) noexcept
{
	return std::hash<int>()(binding.action) ^
	       (std::hash<int>()((int32_t)binding.effect) << 1);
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
	CHECK(bindings.contains(kd.meta_key_id), "Binding doesn't exist");

	meta_key &b = bindings[kd.meta_key_id];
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

	action &a = actions[b.action];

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
		a.value = (uint32_t)(!((bool)a.value));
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
	set_bit(owner_to_dirt_actions[b.owner.id], b.action);
}

} // namespace

void new_input::bind(key k, meta_key b) noexcept
{
	CHECK((b.action >= 0 && b.action < (slot_t)std::size(actions)),
	      "Action is out of bounds you tried: " << b.action);

	key_data kd{};
	kd.meta_key_id = get_hash(b);

	keys[k] = kd;

	if (!bindings.contains(kd.meta_key_id))
	{
		bindings[kd.meta_key_id] = b;
	}

	if (!owner_to_dirt_actions.contains(b.owner.id))
	{
		owner_to_dirt_actions[b.owner.id] = 0;
	}
}

void new_input::key_callback(key k, key_state new_state) noexcept
{
	if (!keys.contains(k))
	{
		LOG("Key isn't bound: " << (key_t)k);
		return;
	}

	key_data &kd = keys[k];
	kd.state = new_state;
	process_data(kd);
}

dirty_actions_t new_input::get_dirty_actions(action_owner owner) noexcept
{
	slot_t dirty_mask = owner_to_dirt_actions[owner.id];
	dirty_actions_t dirty_actions{};

	for (size_t i{0}; i < sizeof(slot_t) * 8; ++i)
	{
		const bool dirt_action = (dirty_mask & 1 << i) != 0;
		if (!dirt_action)
		{
			continue;
		}

		// Action 0 is reserved
		action_data ad{(slot_t)i, actions[i].value};
		dirty_actions.insert(ad);
	}

	// Clear dirty flags
	owner_to_dirt_actions[owner.id] = 0;

	return dirty_actions;
}

action_owner new_input::get_new_owner() noexcept
{
	// Leaving 0 free.
	return {++owner_counter};
}

bool new_input::is_dirty(slot_t action) noexcept
{
	for (const auto &pair : owner_to_dirt_actions)
	{
		if ((pair.second & (1 << action)) != 0)
		{
			return true;
		}
	}

	return false;
}

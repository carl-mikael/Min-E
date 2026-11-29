#include "new_input.h"
#include "../macros.h"

#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace
{
using namespace new_input;

using binding_hash = size_t;

// constinit slot_t dirt_actions{0};

// Per key customization
struct key_data
{
	// Which binding is this key connected to
	binding_hash binding;

	// Which state is the key currently in
	key_state state;
};

struct action
{
	// What's the value of this action? I.e. -1 when 'A' is preseed and +1 when
	// 'D' is preseed
	int32_t value{0};
};

constinit uint32_t owner_counter{0};

std::unordered_map<key, key_data> keys{};
std::unordered_map<binding_hash, binding> bindings{};
action actions[sizeof(slot_t)]{};

std::unordered_map<decltype(action_owner::id), slot_t> owner_to_dirt_actions{};

binding_hash get_hash(binding binding) noexcept
{
	const size_t hash = std::hash<int>()(binding.action) ^
	                    (std::hash<int>()((int32_t)binding.effect) << 1);
	LOG("Hash: " << hash);
	return hash;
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

void process_data(key_data data) noexcept
{
	binding &b = bindings[data.binding];
	if (!legal_state_change(b.state, data.state))
	{
		// This should happend, and is a branch we want.
		// It happens when multiple keys are bound to the same thing
		LOG("State change illegal. Ignoring it. This is fine.");
		return;
	}

	// Update state
	b.state = data.state;

	// Should new state effect state/action?
	const bool should_effect =
		(((uint32_t)b.filter & (uint32_t)data.state) != 0);
	if (!should_effect)
	{
		LOG("Shouldn't effect state change. This is fine.");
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
	owner_to_dirt_actions[b.owner.id] |= b.action;
}

} // namespace

void new_input::bind(key k, binding b) noexcept
{
	key_data kd{};
	kd.binding = get_hash(b);

	keys[k] = kd;

	if (!bindings.contains(kd.binding))
	{
		LOG("Adding binding, when binding key: " << (key_t)k);
		bindings[kd.binding] = b;
	}

	if (!owner_to_dirt_actions.contains(b.owner.id))
	{
		LOG("New owner, initializing bitset");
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
		action_data ad{slot_t{1} << i, actions[i + 1].value};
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

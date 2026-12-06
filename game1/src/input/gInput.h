#pragma once

#include "input/new_input.h"
#include <cstdint>

namespace game1
{

enum class input_state : uint8_t
{
	YAxis,
	XAxis,
	Quit,
	ToggleSplitScreen,
	ToggleLineMode,
	MightyAction,
	Change,
	ToggleCursor,
	UOB = 15, // Editor uses 15+. This isn't very good ik.
};

void bind_inputs(new_input::action_owner player1) noexcept;

} // namespace game1

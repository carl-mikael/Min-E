#pragma once

#include "input/input.h"
#include <cstdint>

namespace game1
{

enum class input_state : uint8_t
{
	YAxis,
	XAxis,
	ToggleRecord,
	TogglePlayback,
	UOB = 15, // Editor uses 15+. This isn't very good ik.
};

void bind_inputs(input::action_owner player1,
                 input::action_owner no_record) noexcept;

} // namespace game1

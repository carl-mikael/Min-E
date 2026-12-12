#pragma once

namespace MinE
{
struct engine_state_;
}

namespace logic
{

extern "C"
{
	__declspec(dllexport) void
	logic_update(MinE::engine_state_ *state) noexcept;
}

} // namespace logic

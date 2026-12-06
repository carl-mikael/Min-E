#pragma once

#include <cstdint>

namespace MinEMath
{

constexpr inline uint32_t max(const uint32_t a, const uint32_t b) noexcept
{
	return a > b ? a : b;
}

} // namespace MinEMath

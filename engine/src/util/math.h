#pragma once

#include <cstddef>
#include <cstdint>

namespace MinEMath
{

constexpr inline uint32_t max(const uint32_t a, const uint32_t b) noexcept
{
	return a > b ? a : b;
}

constexpr inline size_t max(const size_t a, const size_t b) noexcept
{
	return a > b ? a : b;
}

constexpr inline size_t min(const size_t a, const size_t b) noexcept
{
	return a < b ? a : b;
}

} // namespace MinEMath

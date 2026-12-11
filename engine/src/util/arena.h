#pragma once

#include <cstddef>
#include <cstdint>

namespace mem
{
struct arena
{
	std::byte *buffer;
	size_t base;
	size_t capacity;
};

inline constexpr size_t MIN_ARENA_CAPACITY{UINT16_MAX + 1};

bool create_arena(const size_t capacity, arena &out_arena) noexcept;

void copy_arena(arena *dst, arena *src, const size_t bytes) noexcept;

bool destroy_arena(arena &in_arena) noexcept;

// Only for arenas which content is aligned all the same
bool allocate_same_alignment(const size_t bytes, arena &in_arena,
                             void **out_mem) noexcept;

bool allocate_same_alignment_handle(
	const size_t bytes, arena &in_arena, void **out_mem,
	decltype(mem::arena::base) &out_mem_base) noexcept;

bool get_obj_at_chill(const arena &in_arena, const size_t obj_size,
                      const size_t index, void **out_obj) noexcept;

constexpr inline void *get_obj_at(const arena &in_arena, const size_t obj_size,
                                  const size_t index) noexcept
{
	return in_arena.buffer + (obj_size * index);
}

constexpr inline bool obj_in_range(const arena &in_arena, const size_t obj_size,
                                   const size_t index) noexcept
{
	return obj_size * index < in_arena.base;
}

constexpr inline decltype(mem::arena::base)
get_index_of_end(const arena &in_arena, size_t element_size) noexcept
{
	return in_arena.base / element_size;
}

constexpr inline decltype(mem::arena::base)
get_last_e_idx(const arena &in_arena, size_t element_size) noexcept
{
	return get_index_of_end(in_arena, element_size) - 1;
}

// Helper to iterate over arena mem
template <typename T> struct it
{
	std::byte *obj;
	const size_t obj_size;

	constexpr bool operator==(const it &other) const noexcept
	{
		return obj == other.obj;
	}

	constexpr bool operator!=(const it &other) const noexcept
	{
		return !(*this == other);
	}

	constexpr T &get() const noexcept { return *reinterpret_cast<T *>(obj); }

	// Prefix
	constexpr it &operator++() noexcept
	{
		obj = (obj + obj_size);
		return *this;
	}

	// Postfix
	constexpr it &operator++(int steps) noexcept
	{
		obj = obj + (obj_size * steps);
		return *this;
	}
};

template <typename T> inline mem::it<T> begin(arena &in_arena) noexcept
{
	return mem::it<T>{in_arena.buffer, sizeof(T)};
}

template <typename T> inline mem::it<T> end(arena &in_arena) noexcept
{
	return mem::it<T>{(in_arena.buffer + in_arena.base), sizeof(T)};
}

} // namespace mem

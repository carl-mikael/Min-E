#pragma once

#include "arena.h"
#include <cstddef>
#include <cstdint>

namespace ecs
{
struct storage
{
	// I think it would be most efficent if everything was stored in one arena,
	// having bookkeeping first. I'll simplify it to get started tho.

	mem::arena bookkeeping;
	mem::arena components;
};

struct entity
{
	uint32_t id;
};

using entity_id_t = decltype(entity::id);

bool get_component_chill(const storage &in_storage, const entity &in_entity,
                         const size_t component_size,
                         void **component) noexcept;

// Sets bookkeeping bytes to highest entity id + 1.
bool allocate_component_chill(storage &in_storage, const entity &in_entity,
                              const size_t component_size,
                              void **out_mem) noexcept;

// Allocates at least 64kb per areana. But, the arena's capacity is set to
// whatever you supply. So it can be used as a source of truth for allocating
// space on the GPU.
bool create_storage(const size_t entity_capacity, const size_t component_size,
                    storage &out_storage) noexcept;

bool create_copy(storage *src, const size_t component_size,
                 storage &out_copy) noexcept;

// Bookkeeping bytes copied = bookkeeping.base * size(entity::id). In
// allocate_component_chill bookkeeping.base is set to the highest entity id
// + 1. (converting from idx to counter)
void copy_storage(storage *dst, storage *src) noexcept;

bool destroy_storage(storage &in_storage) noexcept;

// You should probably use the iterators instead
void run_procedure(storage &in_storage, const size_t component_size,
                   void (*procedure)(void *component), size_t start_idx,
                   size_t end_idx) noexcept;

constexpr inline auto add_raw(storage &in_storage, const entity &in_entity,
                              auto &&component) noexcept
{
	void *mem;
	allocate_component_chill(in_storage, in_entity, sizeof(decltype(component)),
	                         &mem);
	return new (mem) auto(component);
}

// Does not follow bookkeeping. Iterates over the mem in components as its
// currently laid out.
template <typename T> inline mem::it<T> comp_begin(storage &in_storage) noexcept
{
	return mem::begin<T>(in_storage.components);
}

// Does not follow bookkeeping. Iterates over the mem in components as its
// currently laid out.
template <typename T> inline mem::it<T> comp_end(storage &in_storage) noexcept
{
	return mem::end<T>(in_storage.components);
}

inline bool entity_in_range(storage &in_storage, const entity e) noexcept
{
	return e.id >= 0 &&
	       e.id < mem::get_index_of_end(in_storage.bookkeeping,
	                                    sizeof(decltype(entity::id)));
}

} // namespace ecs

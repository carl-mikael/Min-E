#include "ecs.h"
#include "../macros.h"
#include "arena.h"
#include "math.h"
#include <basetsd.h>
#include <cstring>

namespace
{

inline constexpr size_t get_arena_bytes(const size_t bytes_needed) noexcept
{
	return MinEMath::max(mem::MIN_ARENA_CAPACITY, bytes_needed);
}

} // namespace

bool ecs::get_component_chill(const storage &in_storage,
                              const entity &in_entity,
                              const size_t component_size,
                              void **component) noexcept
{
	entity_id_t *component_index_p;
	component_index_p = (entity_id_t *)mem::get_obj_at(
		in_storage.bookkeeping, sizeof(entity_id_t), in_entity.id);

	GOODERT((mem::obj_in_range(in_storage.components, component_size,
	                           *component_index_p)),
	        "Brrrrrotha, you've messed up");

	const bool component_idx_in_range = mem::obj_in_range(
		in_storage.components, component_size, *component_index_p);

	if (!component_idx_in_range)
	{
		LOG("Component idx not in range, component idx: " << in_entity.id);
		return false;
	}

	*component = mem::get_obj_at(in_storage.components, component_size,
	                             *component_index_p);
	return true;
}

bool ecs::allocate_component_chill(storage &in_storage, const entity &in_entity,
                                   const size_t component_size,
                                   void **out_mem) noexcept
{
	using arena_base_t = decltype(mem::arena::base);
	arena_base_t mem_base;
	const bool allocated_component = mem::allocate_same_alignment_handle(
		component_size, in_storage.components, out_mem, mem_base);

	if (!allocated_component)
	{
		LOG("Failed to allocate component");
		return false;
	}

	arena_base_t component_idx = mem_base / component_size;

	void *redirect_slot =
		in_storage.bookkeeping.buffer + (sizeof(entity::id) * in_entity.id);

	std::memcpy(redirect_slot, &component_idx, sizeof(component_idx));

	// Set bookkeeping base to whatever the largest entity idx is. Right now the
	// entity id is a counter, so I'll use it to know how many entities the
	// storage contains. Nvm. Don't actually use this. +1 because redirect_slot
	// is idx and we store a counter. I'AM USING THIS IN COPY_STORAGE, TO KNOW
	// HOW MUCH OF BOOKKEEPING TO COPY.
	in_storage.bookkeeping.base = MinEMath::max(
		(decltype(entity::id))in_storage.bookkeeping.base,
		(*static_cast<decltype(entity::id) *>(redirect_slot)) + 1);

	return true;
}

bool ecs::create_storage(const size_t entity_capacity,
                         const size_t component_size,
                         storage &out_storage) noexcept
{
	const size_t component_bytes = entity_capacity * component_size;
	const size_t component_arena_bytes = get_arena_bytes(component_bytes);

	const size_t bookkeeping_bytes = entity_capacity * sizeof(entity::id);
	const size_t bookkeeping_arena_bytes = get_arena_bytes(bookkeeping_bytes);

	CHECK(mem::create_arena(component_arena_bytes, out_storage.components),
	      "Failed to create components arena");
	out_storage.components.capacity = component_bytes;
	CHECK(mem::create_arena(bookkeeping_arena_bytes, out_storage.bookkeeping),
	      "Failed to create bookkeeping arena");
	out_storage.bookkeeping.capacity = bookkeeping_bytes;

	return true;
}

bool ecs::create_copy(storage *src, const size_t component_size,
                      storage &out_copy) noexcept
{
	const size_t entity_cap = src->components.base / component_size;
	const bool success = create_storage(entity_cap, component_size, out_copy);

	GOODERT((success), "Failed creating storage when creating copy");
	if (!success)
	{
		return false;
	}
	copy_storage(&out_copy, src);

	return true;
}

void ecs::copy_storage(storage *dst, storage *src) noexcept
{
	// See allocate_component_chill
	const size_t bookkeeping_bytes = src->bookkeeping.base * sizeof(entity::id);
	mem::copy_arena(&dst->bookkeeping, &src->bookkeeping, bookkeeping_bytes);
	mem::copy_arena(&dst->components, &src->components, src->components.base);
}

bool ecs::destroy_storage(storage &in_storage) noexcept
{
	return mem::destroy_arena(in_storage.bookkeeping) &&
	       mem::destroy_arena(in_storage.components);
}

void ecs::run_procedure(storage &in_storage, const size_t component_size,
                        void (*procedure)(void *component), size_t start_idx,
                        size_t end_idx) noexcept
{
	std::byte *end = in_storage.components.buffer + (end_idx * component_size);
	for (std::byte *component =
	         in_storage.components.buffer + (start_idx * component_size);
	     component != end; component += component_size)
	{
		procedure((void *)component);
	}
}

#include "new_rend.h"
#include "core/types.h"
#include <cstdint>
#include <glad/glad.h>

// number type for number of meshes
using meshes_t = uint32_t;

namespace
{

enum class e_storage_flag : int32_t
{
	None = -1,
	// CPU can't change the data in the storage after uploading it
	closed = 0,
	// CPU can call glBufferSubData
	open = GL_DYNAMIC_STORAGE_BIT,
};

template <class T>
// T is used to know how many bytes to allocate for
void create_new_storage(const T *data, const uint32_t elements,
                        rend::storage_ &out_storage) noexcept
{
	out_storage = {};
	glCreateBuffers(1, &out_storage.handle);
	out_storage.bytes_allocated = sizeof(T) * elements;

	glNamedBufferStorage(out_storage.handle, out_storage.bytes_allocated, data,
	                     (int32_t)e_storage_flag::closed);
}

template <class T>
// T is used to know how many bytes to allocate for
void allocate_new_storage(const uint32_t elements,
                          rend::storage_ &out_storage) noexcept
{
	out_storage = {};
	glCreateBuffers(1, &out_storage.handle);
	out_storage.bytes_allocated = sizeof(T) * elements;

	glNamedBufferStorage(out_storage.handle, out_storage.bytes_allocated,
	                     nullptr, (int32_t)e_storage_flag::open);
}

} // namespace

void rend::create_texture_map_storage(const uint32_t nr_of_meshes,
                                      storage_ &out_storage) noexcept
{
	out_storage = {};
	allocate_new_storage<meshes_t>(nr_of_meshes, out_storage);
}

void rend::create_transform_map_storage(const uint32_t nr_of_meshes,
                                        const index_t *indices,
                                        storage_ &out_storage) noexcept
{
	create_new_storage(indices, nr_of_meshes, out_storage);
}

void rend::create_mesh_map_storage(const uint32_t nr_of_meshes,
                                   storage_ &out_storage) noexcept
{
	allocate_new_storage<meshes_t>(nr_of_meshes, out_storage);
}

void rend::create_draw_map_storage(const uint32_t nr_of_meshes,
                                   storage_ &out_storage) noexcept
{
	allocate_new_storage<meshes_t>(nr_of_meshes, out_storage);
}

void rend::create_bounding_box_storage(const uint32_t nr_of_unique_meshes,
                                       rect_ *aabbs,
                                       storage_ &out_storage) noexcept
{
	create_new_storage(aabbs, nr_of_unique_meshes, out_storage);
}

void rend::create_draw_command_storage(const uint32_t nr_of_unique_meshes,
                                       draw_command_ *draw_commands,
                                       storage_ &out_storage) noexcept
{
	create_new_storage(draw_commands, nr_of_unique_meshes, out_storage);
}

void rend::create_transform_storage(const uint32_t nr_of_models,
                                    storage_ &out_storage) noexcept
{
	allocate_new_storage<meshes_t>(nr_of_models, out_storage);
}

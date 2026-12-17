#include "new_rend.h"

#include "core/types.h"
#include "glslSemantics.h"

#include "glm/ext/matrix_float4x4.hpp"
#include "new_rend.h"
#include <cstdint>
#include <glad/glad.h>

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

void rend::create_world(
	const meshes_t nr_unique_meshes, const meshes_t nr_mesh_instances,
	const uint32_t nr_model_instances, const meshes_t *transform_map_indices,
	const rect_ *bounding_boxes, const draw_command_ *draw_commands,
	const uint32_t nr_of_texture, const unsigned char *tex_data,
	world_ &out_world) noexcept
{
	allocate_texture_map_storage(nr_mesh_instances, out_world.texture_map);
	create_transform_map_storage(nr_mesh_instances, transform_map_indices,
	                             out_world.transform_map);
	allocate_mesh_map_storage(nr_mesh_instances, out_world.mesh_map);
	allocate_draw_map_storage(nr_mesh_instances, out_world.draw_map);
	create_bounding_box_storage(nr_unique_meshes, bounding_boxes,
	                            out_world.bounding_boxes);
	create_draw_command_storage(nr_unique_meshes, draw_commands,
	                            out_world.draw_commands);
	allocate_transform_storage(nr_model_instances, out_world.transforms);
	create_texture_storage(nr_of_texture, tex_data, out_world.textures);
}

void rend::allocate_texture_map_storage(const meshes_t nr_of_meshes,
                                        storage_ &out_storage) noexcept
{
	allocate_new_storage<meshes_t>(nr_of_meshes, out_storage);
}

void rend::set_texture_map_data(const storage_ &storage,
                                const meshes_t *indices) noexcept
{
	glBufferSubData(storage.handle, 0, storage.bytes_allocated, indices);
}

void rend::bind_texture_map(const storage_ &storage) noexcept
{
	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_TEXTURE_MAP, storage.handle);
}

void rend::create_transform_map_storage(const meshes_t nr_of_meshes,
                                        const index_t *indices,
                                        storage_ &out_storage) noexcept
{
	create_new_storage(indices, nr_of_meshes, out_storage);
}

void rend::bind_transform_map(const storage_ &storage) noexcept
{
	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_TRANSFORM_MAP, storage.handle);
}

void rend::allocate_mesh_map_storage(const meshes_t nr_of_meshes,
                                     storage_ &out_storage) noexcept
{
	allocate_new_storage<meshes_t>(nr_of_meshes, out_storage);
}

void rend::set_mesh_map_data(const storage_ &storage,
                             const meshes_t *indices) noexcept
{
	glBufferSubData(storage.handle, 0, storage.bytes_allocated, indices);
}

void rend::bind_mesh_map(const storage_ &storage) noexcept
{
	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_MESH_MAP, storage.handle);
}

void rend::allocate_draw_map_storage(const meshes_t nr_of_meshes,
                                     storage_ &out_storage) noexcept
{
	allocate_new_storage<meshes_t>(nr_of_meshes, out_storage);
}

void rend::bind_draw_map(const storage_ &storage) noexcept
{
	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_DRAW_MAP, storage.handle);
}

void rend::create_bounding_box_storage(const meshes_t nr_of_unique_meshes,
                                       const rect_ *aabbs,
                                       storage_ &out_storage) noexcept
{
	create_new_storage(aabbs, nr_of_unique_meshes, out_storage);
}

void rend::bind_bounding_box_storage(const storage_ &storage) noexcept
{
	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_BOUNDING_BOXES, storage.handle);
}

void rend::create_draw_command_storage(const meshes_t nr_of_unique_meshes,
                                       const draw_command_ *draw_commands,
                                       storage_ &out_storage) noexcept
{
	create_new_storage(draw_commands, nr_of_unique_meshes, out_storage);
}

void rend::bind_draw_commands_storage(const storage_ &storage) noexcept
{
	glBindBuffer(GL_DRAW_INDIRECT_BUFFER, storage.handle);
}

void rend::allocate_transform_storage(const uint32_t nr_of_models,
                                      storage_ &out_storage) noexcept
{
	allocate_new_storage<glm::mat4>(nr_of_models, out_storage);
}

void rend::set_transform_data(const storage_ &storage, float *mat4s) noexcept
{
	glBufferSubData(storage.handle, 0, storage.bytes_allocated, mat4s);
}

void rend::bind_transform_storage(const storage_ &storage) noexcept
{
	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_TRANSFORMS, storage.handle);
}

void rend::create_texture_storage(const uint32_t nr_of_textures,
                                  const unsigned char *tex_data_arr,
                                  storage_ &out_storage) noexcept
{
	glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &out_storage.handle);
	glTextureParameteri(out_storage.handle, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTextureParameteri(out_storage.handle, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTextureParameteri(out_storage.handle, GL_TEXTURE_MIN_FILTER,
	                    GL_LINEAR_MIPMAP_LINEAR);
	glTextureParameteri(out_storage.handle, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	constexpr int mipmaps = 1;
	constexpr uint32_t texture_size = 1024;
	constexpr GLenum pixel_data = GL_RGBA8;
	// This is dependant on which format that's being used.
	// nr of channels * bytes per channel
	constexpr uint32_t bytes_per_pixel = 4 * 1;
	glTextureStorage3D(out_storage.handle, mipmaps, pixel_data, texture_size,
	                   texture_size, nr_of_textures);

	glTextureSubImage3D(out_storage.handle, 0, 0, 0, 0, texture_size,
	                    texture_size, nr_of_textures, GL_RGB, GL_UNSIGNED_BYTE,
	                    tex_data_arr);

	// This should only be useful as information on how much as been allocated
	// to the GPU
	out_storage.bytes_allocated = texture_size * texture_size * bytes_per_pixel;
}

void rend::bind_texture_storage(const storage_ &storage) noexcept
{
	glBindTextureUnit(TEX3D, storage.handle);
}

void rend::draw(const storage_ &draw_commands) noexcept
{
	// BEFORE CALLING THIS FUNCTION
	// - [ ] update dirty transforms mappings
	// - [ ] update dirty mesh mappings
	// - [ ] update dirty texture mappings

	// IN THIS FUNCTION? AFTER MAPPINGS HAVE BEEN UPDATED
	// - [ ] Zero out DrawMap, meaning resetting which instances to draw
	// - [ ] Zero out DrawCommands' instance counts, meaning resetting how many
	// - [ ] instances and which to draw

	//  -[ ] Run CullComputeShader, setting which instances to draw in DrawMap
	//  and increasing DrawCommands' instance counts for visible instances

	const uint32_t draw_command_bytes = sizeof(rend::draw_command_);
	const uint32_t nr_of_draw_commands =
		(draw_commands.bytes_allocated / draw_command_bytes);

	// A draw call for every unique mesh, no matter if it's visible or not
	glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, (void *)0,
	                            nr_of_draw_commands, draw_command_bytes);
}

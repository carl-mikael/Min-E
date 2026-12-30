#pragma once

#include "core/types.h"

#include <cstdint>

namespace rend
{

// The type triangle indices use
using index_t = uint32_t;

// number type for number of meshes
using meshes_t = uint32_t;

struct draw_command_
{
	uint32_t index_count;
	uint32_t instance_count;
	uint32_t first_index;
	uint32_t base_vertex;
	uint32_t base_instance;
};

struct storage_
{
	uint32_t handle;
	uint32_t bytes_allocated;
};

struct world_
{
	// InstanceIdx -> textureIdx
	storage_ texture_map;
	// InstanceIdx -> transformIdx(/ModelIdx)
	storage_ transform_map;
	// InstanceIdx -> meshIdx
	storage_ mesh_map;

	// MeshIdx(/gl_DrawID) -> InstanceIdx
	storage_ draw_map;

	// MeshIdx -> aabb
	storage_ bounding_boxes;

	// MeshIdx -> DrawCommand
	storage_ draw_commands;

	// TransformIdx(/ModelIdx) -> Transform
	storage_ transforms;
	// TextureIdx -> Texture
	// storage_ textures;
};

void create_and_bind_debug_storage(const uint32_t nr_bytes,
                                   storage_ &out_storage) noexcept;

void create_camera_storage(storage_ &out_camera) noexcept;
void upload_projection(const storage_ &camera, const float *m44) noexcept;
void upload_view(const storage_ &camera, const float *m44) noexcept;

// Allocate all storages. Upload static data.
// void create_world(
// 	const vertex *vertices, const uint32_t vertex_count,
// 	const uint32_t *indices, const uint32_t index_count,
// 	const meshes_t nr_unique_meshes, const meshes_t nr_mesh_instances,
// 	const uint32_t nr_model_instances, const meshes_t *transform_map_indices,
// 	const rect_ *bounding_boxes, const draw_command_ *draw_commands,
// 	const uint32_t nr_of_texture, const unsigned char *tex_data_arr[],
// 	world_ &out_world) noexcept;

// void use_world(const world_ &world) noexcept;

// nr_of_meshes = total number of meshes to be drawn (cube, cube, trunk, leaves)
// nr_of_unique_meshes = number of different meshes (cube, trunk, leaves)
// nr_of_models = number of models to draw (cube, cube, tree)

void allocate_texture_map_storage(const meshes_t nr_of_meshes,
                                  storage_ &out_storage) noexcept;

void set_texture_map_data(const storage_ &storage,
                          const meshes_t *indices) noexcept;

void bind_texture_map(const storage_ &storage) noexcept;

// The transform map shouldn't change after it has been uploaded as it describes
// which model/transform each mesh belongs to
void create_transform_map_storage(const meshes_t nr_of_meshes,
                                  const meshes_t *indices,
                                  storage_ &out_storage) noexcept;

void bind_transform_map(const storage_ &storage) noexcept;

void allocate_mesh_map_storage(const meshes_t nr_of_meshes,
                               storage_ &out_storage) noexcept;

void set_mesh_map_data(const storage_ &storage,
                       const meshes_t *indices) noexcept;

void update_mesh_map_data(const storage_ &storage, const uint32_t byte_offset,
                          const uint32_t *indices,
                          const uint32_t nr_bytes) noexcept;

void bind_mesh_map(const storage_ &storage) noexcept;

// Compute Shader should set the values
void allocate_draw_map_storage(const meshes_t nr_of_meshes,
                               storage_ &out_storage) noexcept;

// Compute Shader should set the values
void bind_draw_map(const storage_ &storage) noexcept;

void create_bounding_box_storage(const meshes_t nr_of_unique_meshes,
                                 const cuboid_ *aabbs,
                                 storage_ &out_storage) noexcept;

void bind_bounding_box_storage(const storage_ &storage) noexcept;

void create_draw_command_storage(const meshes_t nr_of_unique_meshes,
                                 const draw_command_ *draw_commands,
                                 storage_ &out_storage) noexcept;

void bind_draw_commands_to_ssbo(const storage_ &storage) noexcept;

void bind_draw_commands_to_indirect(const storage_ &storage) noexcept;

void allocate_transform_storage(const uint32_t nr_of_models,
                                storage_ &out_storage) noexcept;

void set_transform_data(const storage_ &storage, float *mat4s) noexcept;

void bind_transform_storage(const storage_ &storage) noexcept;

// Uses: format = RGBA8, width = 1024, height = 1024
void create_texture_storage(const uint32_t nr_of_textures,
                            const unsigned char **tex_data_arr,
                            storage_ &out_storage) noexcept;

void bind_texture_storage(const storage_ &storage) noexcept;

void draw(const world_ &world) noexcept;

} // namespace rend

// Idea to get type safety for the storage_s. But, it felt like too much
// writing, and like I would mess of the type I specified instead..., and I'm
// not a big fan of templating. Maybe I'll change my mind, and add it later. I
// wrote that and then proceeded to do the whole cpp file using templating.
//
// enum class e_type : uint8_t
// {
// 	None,
// 	transform_map,
// 	texture_map,
// };

// template <e_type type> struct storage_
// {
// 	meshes_t handle;
// 	meshes_t bytes_allocated;
// };

// storage_<e_type::transform_map> transform_map;

// void create_transform_map(
// 	const meshes_t *indices, const meshes_t bytes,
// 	storage_<e_type::transform_map> &out_transform_map) noexcept;

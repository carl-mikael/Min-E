#pragma once

#include "core/types.h"

#include <cstdint>

namespace rend
{

using index_t = uint32_t;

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

// "New" scene_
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
	storage_ textures;
};

// nr_of_meshes = total number of meshes to be drawn (cube, cube, trunk, leaves)
// nr_of_unique_meshes = number of different meshes (cube, trunk, leaves)
// nr_of_models = number of models to draw (cube, cube, tree)

void create_texture_map_storage(const uint32_t nr_of_meshes,
                                storage_ &out_storage) noexcept;

// The transform map shouldn't change after it has been uploaded as it describes
// which model/transform each mesh belongs to
void create_transform_map_storage(const uint32_t nr_of_meshes,
                                  const uint32_t *indices,
                                  storage_ &out_storage) noexcept;

void create_mesh_map_storage(const uint32_t nr_of_meshes,
                             storage_ &out_storage) noexcept;

void create_draw_map_storage(const uint32_t nr_of_meshes,
                             storage_ &out_storage) noexcept;

void create_bounding_box_storage(const uint32_t nr_of_unique_meshes,
                                 rect_ *aabbs, storage_ &out_storage) noexcept;

void create_draw_command_storage(const uint32_t nr_of_unique_meshes,
                                 draw_command_ *draw_commands,
                                 storage_ &out_storage) noexcept;

void create_transform_storage(const uint32_t nr_of_models,
                              storage_ &out_storage) noexcept;

// Uses: format = RGBA8, width = 1024, height = 1024
void create_texture_storage(const uint32_t nr_of_textures,
                            const unsigned char **tex_data_arr,
                            storage_ &out_storage) noexcept;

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
// 	uint32_t handle;
// 	uint32_t bytes_allocated;
// };

// storage_<e_type::transform_map> transform_map;

// void create_transform_map(
// 	const uint32_t *indices, const uint32_t bytes,
// 	storage_<e_type::transform_map> &out_transform_map) noexcept;

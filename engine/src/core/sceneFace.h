#pragma once

#include "renderer/renderer.h"
#include "util/ecs.h"
#include <cstddef>
#include <cstdint>

namespace am
{
struct model_handle_;
struct objects_data;
struct mesh_data_;
} // namespace am

namespace MinE
{
struct engine_state_;
}

namespace core
{

struct transform_comp
{
	// glm::mat4
	alignas(16) unsigned char value[64];
};

struct model_comp
{
	uint32_t value;
};

// struct mesh_comp
// {
// 	// renderer::draw_command. Might make it redirect instead.
// 	alignas(4) unsigned char value[20];
// };

struct texture_comp
{
	// index to texture in storage3D
	uint32_t value;
};

struct scene_input_
{
	const char *const scene_path;
	const uint32_t max_entities;
	const uint32_t max_instances;
};

struct entity_state_
{
	size_t capacity;
	size_t count;
	ecs::storage transform_storage;
	ecs::storage mesh_storage;
	ecs::storage texture_storage;
};

struct am_scene_handle_
{
	uint32_t value;
};

// Index into scenes_array_
struct scene_handle_
{
	uint32_t index;
};

struct scene_
{
	// You store scene_data_ in am_state_
	entity_state_ entities;
	renderer::scene_ rend_data;
	// Handle to am_state_
	am_scene_handle_ am_handle;
};

struct scenes_array_
{
	// I'll make this a vector/use arena if I need later
	scene_ data[3];
	uint32_t size;
	uint32_t max_scenes = (sizeof(data) / sizeof(data[0]));
};

struct scenes_
{
	scene_handle_ current;
	scenes_array_ scenes;
};

void delete_scenes(scenes_ *scenes) noexcept;

void delete_entity_state(entity_state_ *ent_state) noexcept;

void create_entity_state_copy(entity_state_ *src,
                              entity_state_ &out_copy) noexcept;

void create_scenes_state_copy(scenes_ *src, scenes_ &out_copy) noexcept;

// Hopefully returns prvalue
// [[nodiscard]]
// mesh_comp create_mesh_comp(const am::mesh_handle_ *mesh_handle) noexcept;

// Create and add entity to current entity state
void create_entity(core::entity_state_ &entity_state, const float pos[3],
                   const uint32_t model_idx,
                   const uint32_t texture_idx) noexcept;

void hide_entity(core::entity_state_ &entity_state,
                 ecs::entity *entity) noexcept;

void add_scene(MinE::engine_state_ *state, const scene_input_ &scene_input,
               scene_handle_ &out_handle) noexcept;

void set_scene_from_file(MinE::engine_state_ *state,
                         const char *scene_file) noexcept;

void set_scene_from_handle(MinE::engine_state_ *state,
                           const scene_handle_ scene) noexcept;

// void reload_current_scene(MinE::engine_state_ *state) noexcept;

void upload_scene_data(scene_ &scene) noexcept;

bool write_scene(const char *const in_scene_file,
                 MinE::engine_state_ *state) noexcept;

void get_current_scene(scenes_ &scenes, scene_ &out_scene) noexcept;

void upload_mesh_data(MinE::engine_state_ *state,
                      const am::mesh_data_ *mesh_data) noexcept;

void upload_models_from_disk(MinE::engine_state_ *state,
                             const char *const files[],
                             const uint32_t file_count) noexcept;

void upload_textures(MinE::engine_state_ *state, const char *textures[],
                     const uint32_t texture_count) noexcept;

void upload_assets(MinE::engine_state_ *state, const char *const model_files[],
                   const uint32_t model_count, const char *const textures[],
                   const uint32_t texture_count) noexcept;

// Does not create a new underlying render state copy, it does a shallow
// copy (it's the same vao).
void create_copy_state(MinE::engine_state_ *state,
                       MinE::engine_state_ &out_copy) noexcept;

void delete_state(MinE::engine_state_ *state) noexcept;
void save_state(MinE::engine_state_ *state) noexcept;

void use_saved_state(MinE::engine_state_ *state) noexcept;

} // namespace core

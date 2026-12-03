#pragma once

#include <cstddef>
#include <cstdint>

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

struct mesh_comp
{
	// renderer::draw_command. Might make it redirect instead.
	alignas(4) unsigned char value[20];
};

struct texture_comp
{
	// index to texture in storage3D
	uint32_t value;
};

struct scene_input_
{
	const uint32_t texture_size;
	const char **const texture_paths;
	const uint32_t texture_count;
	const char **const model_paths;
	const uint32_t model_count;
	const char *const scene_path;
	const uint32_t entity_capactity;
};

struct scene_handle_
{
	// am::scene_scenes_ idx?
	uint32_t handle;
};

// If this is annoying you could store pointer in engine_state_ and create it in
// go, like with am_state_. Prob better...
struct opaque_ecs_storage
{
	// ecs::storage
	alignas(8) unsigned char mem[48];
};

struct opaque_am_scene_data_
{
	// am::scene_data_
	alignas(8) unsigned char mem[120];
};

struct entity_state_
{
	size_t capacity;
	size_t count;
	opaque_ecs_storage transform_storage;
	opaque_ecs_storage mesh_storage;
	opaque_ecs_storage texture_storage;
};

struct scene_
{
	opaque_am_scene_data_ scene_data;
	entity_state_ entity_state;
};

struct scenes_array_
{
	// I'll make this a vector/use arena if I need later
	scene_ data[2];
	uint32_t size;
	uint32_t capacity;
};

struct scene_state_
{
	scene_handle_ current_scene;
	scenes_array_ scenes_array;
};

void add_scene(MinE::engine_state_ *state,
               const scene_input_ &scene_input) noexcept;

void set_scene(MinE::engine_state_ *state, const scene_handle_ handle) noexcept;

} // namespace core

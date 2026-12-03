#include "sceneFace.h"
#include "../assetManager.h"
#include "../macros.h"
#include "../minE.h"
#include "../renderer/renderer.h"
#include "../util/ecs.h"
#include "glm/ext/matrix_float4x4.hpp"

namespace
{
void create_entity_state(core::entity_state_ &out_entity_state,
                         const size_t max_entities) noexcept
{
	GOODERT((sizeof(core::opaque_ecs_storage) == sizeof(ecs::storage) &&
	         alignof(core::opaque_ecs_storage) == alignof(ecs::storage)),
	        "It needs to match the ecs storage");

	out_entity_state.capacity = max_entities;
	out_entity_state.count = 0;

	CHECK(ecs::create_storage(max_entities, sizeof(core::transform_comp),
	                          *reinterpret_cast<ecs::storage *>(
								  out_entity_state.transform_storage.mem)),
	      "Failed to create transform_storage");

	CHECK(ecs::create_storage(max_entities, sizeof(core::mesh_comp),
	                          *reinterpret_cast<ecs::storage *>(
								  out_entity_state.mesh_storage.mem)),
	      "Failed to create mesh_storage");

	CHECK(ecs::create_storage(max_entities, sizeof(core::texture_comp),
	                          *reinterpret_cast<ecs::storage *>(
								  out_entity_state.texture_storage.mem)),
	      "Failed to create texture_storage");
}

void create_entity(core::entity_state_ &entity_state,
                   const am::model_handle &model_handle,
                   const uint32_t texture_idx) noexcept
{
	LOG("Add entity");
	GOODERT((entity_state.count < entity_state.capacity),
	        "Can't add more entities then capacity allows");

	// Entity count = id. Increase count after assigning.
	ecs::entity new_entity{static_cast<ecs::entity_id_t>(entity_state.count++)};

	// Create transform_comp in place of the arena. Then set the value of it
	// inplace with glm::mat4
	auto transform = ecs::add_raw(
		*reinterpret_cast<ecs::storage *>(entity_state.transform_storage.mem),
		new_entity, core::transform_comp{});
	new (transform->value) glm::mat4{1};

	// Create in place (line above) instead of copying like this
	// std::memcpy(&transform->value[0], glm::value_ptr(glm::mat4{1}),
	//             sizeof(core::transform_comp));

	auto mesh = ecs::add_raw(
		*reinterpret_cast<ecs::storage *>(entity_state.mesh_storage.mem),
		new_entity, core::mesh_comp{});
	new (mesh->value) renderer::draw_command{model_handle.index_count, 1,
	                                         model_handle.first_index,
	                                         model_handle.base_vertex, 0};

	auto texture = ecs::add_raw(
		*reinterpret_cast<ecs::storage *>(entity_state.texture_storage.mem),
		new_entity, core::texture_comp{});
	texture->value = texture_idx;
}

void create_entities(core::entity_state_ &entity_state,
                     const am::scene_data_ &scene_data,
                     const am::model_handles_ &model_handles) noexcept
{
	const int entity_count{
		static_cast<int>(scene_data.objects_data.ids.size())};

	// Construct entities, count instances, and fix instance_offsets
	for (int i{0}; i < entity_count; ++i)
	{
		const uint32_t model_handle_idx = scene_data.objects_data.ids[i];
		// scene_data.objects_data.
		LOG("@TODO: Replace temp texture idx 0 with something stored in scene "
		    "file");
		create_entity(entity_state, model_handles.handles[model_handle_idx], 0);
	}
}

} // namespace

void core::add_scene(MinE::engine_state_ *state,
                     const scene_input_ &scene_input) noexcept
{
	GOODERT((state->scene_state.scenes_array.size >=
	         state->scene_state.scenes_array.capacity),
	        "Scenes would go over capacity, current size: "
	            << state->scene_state.scenes_array.size
	            << " capacity: " << state->scene_state.scenes_array.capacity);

	// Load scene
	CHECK(am::load_scene(scene_input.scene_path, *state->am_state),
	      "Failed to load scene: " << scene_input.scene_path);

	am::scene_data_ &scene_data = state->am_state->scenes.data.back();
	am::model_handles_ &model_handles = state->am_state->model_handles;

	uint32_t new_scene_idx = state->scene_state.scenes_array.size;
	core::scene_ &scene = state->scene_state.scenes_array.data[new_scene_idx];

	// Create entity state
	create_entity_state(scene.entity_state, scene_input.entity_capactity);

	// Create entities
	create_entities(scene.entity_state, scene_data, model_handles);

	// Add to engine state
	// Increase size
	++state->scene_state.scenes_array.size;
}

void core::set_scene(MinE::engine_state_ *state,
                     const scene_handle_ handle) noexcept
{
	// state->scene_state.current = handle;

	// Set current scene to new scene
	// Rebuild draw command
}

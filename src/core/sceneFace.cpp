#include "sceneFace.h"
#include "../assetManager.h"
#include "../macros.h"
#include "../minE.h"
#include "../renderer/renderer.h"
#include "../util/ecs.h"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/gtc/type_ptr.hpp"
#include <cstdint>
#include <vector>

namespace
{
void create_entity_state(core::entity_state_ &out_entity_state,
                         const size_t max_entities) noexcept
{
	GOODERT((sizeof(core::opaque_ecs_storage_) == sizeof(ecs::storage) &&
	         alignof(core::opaque_ecs_storage_) == alignof(ecs::storage)),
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

	// glm::mat4 &glm_transform = *reinterpret_cast<glm::mat4 *>(transform);
	// LOG("test");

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
                     const scene_input_ &scene_input,
                     scene_handle_ &out_handle) noexcept
{
	GOODERT(
		(state->scenes_state.scenes.size < state->scenes_state.scenes.capacity),
		"Scenes would go over capacity, current size: "
			<< state->scenes_state.scenes.size
			<< " capacity: " << state->scenes_state.scenes.capacity);

	// Load scene
	CHECK(am::load_scene(scene_input.scene_path, *state->am_state),
	      "Failed to load scene: " << scene_input.scene_path);

	am::scene_data_ &scene_data = state->am_state->scenes.data.back();
	am::model_handles_ &model_handles = state->am_state->model_handles;

	uint32_t new_scene_idx = state->scenes_state.scenes.size;
	core::scene_ &scene = state->scenes_state.scenes.data[new_scene_idx];

	// Create entity state
	create_entity_state(scene.entities, scene_input.entity_capactity);

	// Create entities
	create_entities(scene.entities, scene_data, model_handles);

	// Add to engine state
	// Get asset handle
	scene.am_handle.value =
		static_cast<decltype(core::am_scene_handle_::value)>(
			state->am_state->scenes.data.size() - 1);

	// Increase size
	++state->scenes_state.scenes.size;

	// -- Get entity storages
	ecs::storage *transform_storage =
		reinterpret_cast<ecs::storage *>(scene.entities.transform_storage.mem);

	ecs::storage &mesh_storage =
		*reinterpret_cast<ecs::storage *>(scene.entities.mesh_storage.mem);

	ecs::storage &texture_storage =
		*reinterpret_cast<ecs::storage *>(scene.entities.texture_storage.mem);

	//  -- Upload and create the data for renderer::scene_
	renderer::scene_ &scene_rend_data = scene.rend_data;
	uint32_t *tex_s_cap = &state->rend_state.tex_storage.capacity;
	GOODERT((tex_s_cap != nullptr && *tex_s_cap > 0 && *tex_s_cap < 100),
	        "I don't think you have created the render state's texture "
	        "storage. If you have and this is because 100 is less then you "
	        "want, remove this check."); // Just checked less then 100 in case
	                                     // it was using uninit mem.

	LOG("Creating tex_map, layers: " << state->rend_state.tex_storage.capacity);
	renderer::create_texture_map(state->rend_state.tex_storage.capacity,
	                             scene_rend_data.tex_map);

	LOG("Uploading tex_map_data");
	renderer::upload_texture_map_data(
		scene_rend_data.tex_map, 0, texture_storage.components.base,
		(uint32_t *)texture_storage.components.buffer);

	renderer::float_view models_matrices_view{
		.data = (float *)transform_storage->components.buffer,
		.bytes = transform_storage->components.base};

	// std::vector<glm::mat4>
	// debug_transforms(transform_storage->components.base /
	//                                         sizeof(glm::mat4));
	// std::memcpy(glm::value_ptr(debug_transforms.front()),
	//             models_matrices_view.data, models_matrices_view.bytes);
	// LOG("test"); // The transforms are good

	LOG("Uploading model_matrices");
	renderer::upload_model_matrices(models_matrices_view,
	                                scene_rend_data.model_matrices);

	renderer::command_view cv{.data =
	                              reinterpret_cast<renderer::draw_command *>(
									  mesh_storage.components.buffer),
	                          .bytes = mesh_storage.components.base};

	LOG("Uploading commands");
	renderer::upload_draw_commands(cv, scene_rend_data.commands);

	std::vector<glm::vec3> instance_offsets{glm::vec3{0}, glm::vec3{0}};
	LOG("Uploading offsets");
	CHECK(renderer::upload_instance_offsets(
			  {.data = glm::value_ptr(instance_offsets.front()),
	           .bytes = instance_offsets.size() * sizeof(instance_offsets[0])},
			  scene_rend_data.instance_offsets),
	      "Failed uploading instance offsets");

	// Create and set out handle
	out_handle = core::scene_handle_{new_scene_idx};
}

void core::set_scene(MinE::engine_state_ *state,
                     const char *scene_file) noexcept
{
	const auto scene_idx = am::get_scene_idx(*state->am_state, scene_file);
	const bool scene_not_loaded = (scene_idx == -1);

	core::scene_handle_ scene{};
	if (scene_not_loaded)
	{
		core::scene_input_ scene_input{scene_file, 100};
		core::add_scene(state, scene_input, scene);
	}
	else
	{
		scene.index = static_cast<uint32_t>(scene_idx);
	}

	core::set_scene(state, scene);
}

void core::set_scene(MinE::engine_state_ *state,
                     const scene_handle_ handle) noexcept
{
	// Set current scene to new scene
	state->scenes_state.current = handle;

	// Bind current scene's stuff
	core::scene_ &current_scene =
		state->scenes_state.scenes.data[state->scenes_state.current.index];

	renderer::scene_ &rend_scene = current_scene.rend_data;
	renderer::use_texture_map(rend_scene.tex_map);
	renderer::use_matrices(rend_scene.model_matrices);
	renderer::use_draw_commands(rend_scene.commands);
	renderer::use_instance_offsets(state->rend_state,
	                               rend_scene.instance_offsets);
}

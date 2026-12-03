// #include "ecsFace.h"
// #include "../assetManager.h"
// #include "../macros.h"
// #include "../minE.h"
// #include "../renderer/renderer.h"
// #include "../util/ecs.h"
// #include "glm/ext/matrix_float4x4.hpp"
// #include <cstring>

// void core::create_entity_state(MinE::entity_state_ &entity_state,
//                                const size_t max_entities) noexcept
// {
// 	GOODERT((sizeof(core::opaque_ecs_storage) == sizeof(ecs::storage) &&
// 	         alignof(core::opaque_ecs_storage) == alignof(ecs::storage)),
// 	        "It needs to match the ecs storage");

// 	entity_state.capacity = max_entities;
// 	entity_state.count = 0;
// 	CHECK(ecs::create_storage(max_entities, sizeof(transform_comp),
// 	                          *reinterpret_cast<ecs::storage *>(
// 								  entity_state.transform_storage.mem)),
// 	      "Failed to create transform_storage");

// 	CHECK(ecs::create_storage(
// 			  max_entities, sizeof(mesh_comp),
// 			  *reinterpret_cast<ecs::storage *>(entity_state.mesh_storage.mem)),
// 	      "Failed to create mesh_storage");

// 	CHECK(ecs::create_storage(max_entities, sizeof(texture_comp),
// 	                          *reinterpret_cast<ecs::storage *>(
// 								  entity_state.texture_storage.mem)),
// 	      "Failed to create texture_storage");
// }

// void core::add_entity(MinE::engine_state_ *state, const uint32_t mesh_idx,
//                       const uint32_t texture_idx) noexcept
// {
// 	LOG("Add entity");
// 	GOODERT((state->entity_state.count < state->entity_state.capacity),
// 	        "Can't add more entities then capacity allows");

// 	// Entity count = id. Increase count after assigning.
// 	ecs::entity new_entity{
// 		static_cast<ecs::entity_id_t>(state->entity_state.count++)};

// 	// Create transform_comp in place of the arena. Then set the value of it
// 	// inplace with glm::mat4
// 	auto transform =
// 		ecs::add_raw(*reinterpret_cast<ecs::storage *>(
// 						 state->entity_state.transform_storage.mem),
// 	                 new_entity, core::transform_comp{});
// 	new (transform->value) glm::mat4{1};

// 	// Create in place (line above) instead of copying like this
// 	// std::memcpy(&transform->value[0], glm::value_ptr(glm::mat4{1}),
// 	//             sizeof(core::transform_comp));

// 	const am::model_handle model_handle =
// 		state->am_state->model_handles.handles[mesh_idx];

// 	auto mesh = ecs::add_raw(
// 		*reinterpret_cast<ecs::storage *>(state->entity_state.mesh_storage.mem),
// 		new_entity, core::mesh_comp{});
// 	new (mesh->value) renderer::draw_command{model_handle.index_count, 1,
// 	                                         model_handle.first_index,
// 	                                         model_handle.base_vertex, 0};

// 	auto texture = ecs::add_raw(*reinterpret_cast<ecs::storage *>(
// 									state->entity_state.texture_storage.mem),
// 	                            new_entity, core::texture_comp{});
// 	texture->value = texture_idx;
// }

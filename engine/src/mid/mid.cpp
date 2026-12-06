// #include "mid.h"
// #include "../macros.h"
// #include "../util/ecs.h"

// #include "glm/ext/matrix_float4x4.hpp"
// #include "glm/ext/matrix_transform.hpp"
// #include "glm/ext/vector_float3.hpp"
// #include "glm/gtc/type_ptr.hpp"
// #include <cstdint>
// #include <vector>

// namespace
// {

// // Needs to be the same type that's stored in texture map ubo
// using texture_t = uint32_t;

// void upload_scene(mid::game_scene &out_game_scene,
//                   const std::vector<float> &in_instance_offsets) noexcept
// {
// 	renderer::upload_texture_map_data(
// 		out_game_scene.model_collection.tex_map_ubo, 0,
// 		out_game_scene.entity_data.texture_storage.components.base,
// 		reinterpret_cast<texture_t *>(
// 			out_game_scene.entity_data.texture_storage.components.buffer));

// 	renderer::float_view models_matrices_view{
// 		.data = reinterpret_cast<float *>(
// 			out_game_scene.entity_data.transform_storage.components.buffer),
// 		.bytes = out_game_scene.entity_data.transform_storage.components.base,
// 	};

// 	renderer::upload_model_matrices(models_matrices_view,
// 	                                out_game_scene.draw_info.matrices_handle);

// 	renderer::command_view cv{
// 		.data = reinterpret_cast<renderer::draw_command *>(
// 			out_game_scene.entity_data.mesh_storage.components.buffer),
// 		.bytes = out_game_scene.entity_data.mesh_storage.components.base};

// 	out_game_scene.draw_info.commands_handle =
// 		renderer::upload_draw_commands(cv);

// 	CHECK(renderer::upload_instance_offsets(
// 			  {.data = in_instance_offsets.data(),
// 	           .bytes =
// 	               in_instance_offsets.size() * sizeof(in_instance_offsets[0])},
// 			  out_game_scene.draw_info.offsets_handle),
// 	      "Failed uploading instance offsets");
// }

// void create_entity_storages(mid::game_scene &game_scene,
//                             const size_t entity_count) noexcept
// {
// 	CHECK(ecs::create_storage(entity_count, sizeof(renderer::draw_command),
// 	                          game_scene.entity_data.mesh_storage),
// 	      "Failed to create mesh_storage");
// 	CHECK(ecs::create_storage(entity_count, sizeof(glm::mat4),
// 	                          game_scene.entity_data.transform_storage),
// 	      "Failed to create transform_storage");
// 	CHECK(ecs::create_storage(entity_count, sizeof(texture_t),
// 	                          game_scene.entity_data.texture_storage),
// 	      "Failed to create texture_storage");
// 	CHECK(ecs::create_storage(entity_count, sizeof(mid::player_component),
// 	                          game_scene.entity_data.player_storage),
// 	      "Failed creating player_storage");
// }

// void set_texture_data(int texture_size, const char *const *const in_textures,
//                       const uint32_t count,
//                       mid::model_collection &model_collection) noexcept
// {
// 	renderer::create_texture3D(texture_size, texture_size,
// 	                           renderer::e_texture_format::RGBA8, count,
// 	                           model_collection.tex_storage_handle);

// 	std::vector<const unsigned char *> texture_data_arr(count);
// 	am::load_textures(in_textures, count, texture_data_arr.data());
// 	renderer::upload_textures(model_collection.tex_storage_handle, 0,
// 	                          texture_data_arr.data(), count);

// 	model_collection.tex_map_ubo = renderer::create_texture_map);
// }

// void set_model_data(const char *const *const in_models, const uint32_t count,
//                     mid::model_collection &mc) noexcept
// {
// 	// @WARNING: bs code watch out. temp am_state_ as I'm refactoring
// 	am::am_state_ am_state{mc.model_handles, {}};
// 	CHECK(am::load_models(in_models, count, mc.collection_data, am_state),
// 	      "Failed to load models");
// 	mc.model_handles = std::move(am_state.model_handles);
// 	// bs end

// 	const float *vertex_data =
// 		am::get_data(mc.collection_data.vertices.front());
// 	am::model_data_sizes mds = am::get_bytes(mc.collection_data);

// 	renderer::float_view v_vertices{vertex_data, mds.vertices_size};
// 	renderer::indices_view v_indices{mc.collection_data.indices.data(),
// 	                                 mds.indices_size};

// 	CHECK(renderer::upload_objects(v_vertices, v_indices, mc.slot, mc.handle),
// 	      "Failed to upload objects");

// 	renderer::add_instance_offset_attr(mc.handle, mc.slot,
// 	                                   mc.instance_offsets_slot);
// }

// void create_scene_entities(const char *const in_scene_path,
//                            mid::game_scene &out_game_scene,
//                            std::vector<float> &out_instance_offsets) noexcept
// {
// 	am::am_state_ am_state{};
// 	CHECK(am::load_scene(in_scene_path, am_state),
// 	      "Failed to load scene: " << in_scene_path);

// 	am::scene_data_ &scene = am_state.scenes.data.back();
// 	std::memcpy(&out_game_scene.start, scene.start_pos,
// 	            sizeof(scene.start_pos));
// 	std::memcpy(&out_game_scene.goal, scene.goal_pos, sizeof(scene.goal_pos));

// 	uint32_t tot_instances{0};
// 	const int entity_count{static_cast<int>(scene.objects_data.ids.size())};
// 	std::vector<float> instance_offsets(scene.objects_data.positions);
// 	out_game_scene.entity_data.entities =
// 		std::vector<ecs::entity>(entity_count);

// 	create_entity_storages(out_game_scene, entity_count);

// 	// Construct entities, count instances, and fix instance_offsets
// 	for (int i{0}; i < entity_count; ++i)
// 	{
// 		// Create entity id
// 		ecs::entity &entity = out_game_scene.entity_data.entities[i];
// 		entity.id = i;

// 		// Create command/"mesh" inplace using mesh_storage
// 		auto command = ecs::add_raw(out_game_scene.entity_data.mesh_storage,
// 		                            entity, renderer::draw_command{});

// 		// Build the draw command
// 		uint32_t model_idx = scene.objects_data.ids[i];
// 		assert(model_idx <
// 		       out_game_scene.model_collection.model_handles.handles.size());
// 		const auto &m_handle =
// 			out_game_scene.model_collection.model_handles.handles[model_idx];
// 		command->index_count = m_handle.index_count;
// 		command->first_index = static_cast<uint32_t>(m_handle.first_index);
// 		command->base_vertex = static_cast<uint32_t>(m_handle.base_vertex);
// 		command->base_instance = tot_instances;
// 		// Using i instead of model_idx allows for creating seperate
// 		// instances of the same mesh data
// 		command->instance_count = scene.objects_data.instance_counts[i];

// 		tot_instances += command->instance_count;

// 		// Create transform
// 		const uint32_t posx_idx = command->base_instance * 3;
// 		const std::vector<float> &scene_positions =
// 			scene.objects_data.positions;
// 		const glm::vec3 model_pos{scene_positions[posx_idx],
// 		                          scene_positions[posx_idx + 1],
// 		                          scene_positions[posx_idx + 2]};

// 		// Zero out this position in instance offsets so we don't use
// 		// "duplicate" offsetets. This pos/translation data is already used for
// 		// model translation.
// 		if (i != 0)
// 		{
// 			std::memcpy((instance_offsets.data() + posx_idx),
// 			            glm::value_ptr(glm::vec3{0}), sizeof(float) * 3);

// 			ecs::add_raw(out_game_scene.entity_data.transform_storage, entity,
// 			             glm::translate(glm::mat4{1}, model_pos));
// 		}
// 		else
// 		{
// 			const glm::vec3 player_start{scene.start_pos[0], scene.start_pos[1],
// 			                             scene.start_pos[2]};
// 			const glm::vec3 player_goal{scene.goal_pos[0], scene.goal_pos[1],
// 			                            scene.goal_pos[2]};
// 			ecs::add_raw(out_game_scene.entity_data.transform_storage, entity,
// 			             glm::inverse(glm::lookAt(player_start, player_goal,
// 			                                      glm::vec3{0, 1, 0})));
// 		}

// 		// Create texture component. i=0 == first texture that's was loaded,
// 		// etc.
// 		// i should have the same type as what's being stored in the vert shader
// 		// texture_map
// 		ecs::add_raw(out_game_scene.entity_data.texture_storage, entity,
// 		             static_cast<texture_t>(i));
// 	}

// 	constexpr size_t player_entity = 0;
// 	ecs::add_raw(out_game_scene.entity_data.player_storage,
// 	             out_game_scene.entity_data.entities[player_entity],
// 	             mid::player_component{});

// 	out_game_scene.draw_info.nr_commands = entity_count;
// 	out_instance_offsets = instance_offsets;
// }

// } // namespace

// void mid::create_game_scene(const scene_input input,
//                             game_scene &out_scene) noexcept
// {
// 	set_texture_data(input.texture_size, input.texture_paths,
// 	                 input.texture_count, out_scene.model_collection);

// 	set_model_data(input.model_paths, input.model_count,
// 	               out_scene.model_collection);

// 	std::vector<float> instance_offsets;
// 	create_scene_entities(input.scene_path, out_scene, instance_offsets);

// 	upload_scene(out_scene, instance_offsets);
// }

// void mid::use_game_scene(game_scene &game_scene) noexcept
// {
// 	renderer::use_matrices(game_scene.draw_info.matrices_handle);
// 	renderer::use_instance_offsets(
// 		game_scene.model_collection.handle,
// 		game_scene.model_collection.instance_offsets_slot,
// 		game_scene.draw_info.offsets_handle);
// 	renderer::use_draw_commands(game_scene.draw_info.commands_handle);
// 	renderer::bind_texture3D(game_scene.model_collection.tex_storage_handle);
// 	renderer::use_texture_map_ubo(game_scene.model_collection.tex_map_ubo);
// }

// void mid::destroy_game_scene(game_scene &in_scene) noexcept
// {
// 	CHECK(ecs::destroy_storage(in_scene.entity_data.mesh_storage) &&
// 	          ecs::destroy_storage(in_scene.entity_data.player_storage) &&
// 	          ecs::destroy_storage(in_scene.entity_data.texture_storage) &&
// 	          ecs::destroy_storage(in_scene.entity_data.transform_storage),
// 	      "Failed to destroy at least one of a game_scene's storages' arenas");
// }

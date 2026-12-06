// #pragma once

// #include "../assetManager.h"
// #include "../renderer/renderer.h"
// #include "../util/ecs.h"

// #include "glm/detail/type_vec2.hpp"
// #include "glm/ext/vector_float3.hpp"
// #include <cstdint>
// #include <vector>

// namespace mid
// {

// struct model_collection
// {
// 	renderer::slot_ slot; // model collection vertices, indices
// 	renderer::slot_ instance_offsets_slot;
// 	am::models_data collection_data;
// 	am::model_handles_ model_handles;
// 	renderer::handle_ handle; // model collection vertices, indices
// 	renderer::texture_map_ tex_map_ubo;
// 	renderer::texture3D_ tex_storage_handle;
// };

// struct game_scene
// {
// 	model_collection model_collection;

// 	struct draw_info
// 	{
// 		renderer::commands_handle commands_handle;
// 		renderer::matrices_handle matrices_handle;
// 		renderer::instance_offsets_handle offsets_handle;
// 		int nr_commands;
// 	} draw_info;

// 	glm::vec3 start;
// 	glm::vec3 goal;

// 	struct entity_data
// 	{
// 		ecs::storage mesh_storage;
// 		ecs::storage transform_storage;
// 		ecs::storage texture_storage;
// 		ecs::storage player_storage;

// 		std::vector<ecs::entity> entities;
// 	} entity_data;
// };

// struct player_component
// {
// 	glm::vec<2, int32_t> movement;
// 	float yaw;
// };

// struct scene_input
// {
// 	int texture_size;
// 	const char **texture_paths;
// 	const uint32_t texture_count;
// 	const char **model_paths;
// 	const uint32_t model_count;
// 	const char *scene_path;
// };

// void create_game_scene(const scene_input in_scene_input,
//                        game_scene &out_scene) noexcept;
// void use_game_scene(game_scene &game_scene) noexcept;

// void destroy_game_scene(game_scene &in_scene) noexcept;

// } // namespace mid

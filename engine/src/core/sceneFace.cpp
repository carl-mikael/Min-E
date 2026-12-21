#include "sceneFace.h"
#include "../assetManager.h"
#include "../macros.h"
#include "../minE.h"
#include "../renderer/renderer.h"
#include "../util/ecs.h"
#include "sceneGraph/sceneGraph.h"

#ifdef EDITOR
#include "../../editor/src/editor.h"
#endif

#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "util/ecs.h"
#include <cstdint>
#include <fstream>
#include <vector>

using tex_t = uint32_t;

namespace
{
void create_entity_state(core::entity_state_ &out_entity_state,
                         const size_t max_entities) noexcept
{
	out_entity_state.capacity = max_entities;
	out_entity_state.count = 0;

	CHECK(ecs::create_storage(max_entities, sizeof(core::transform_comp),
	                          out_entity_state.transform_storage),
	      "Failed to create transform_storage");

	CHECK(ecs::create_storage(max_entities, sizeof(core::mesh_comp),
	                          out_entity_state.mesh_storage),
	      "Failed to create mesh_storage");

	CHECK(ecs::create_storage(max_entities, sizeof(core::texture_comp),
	                          out_entity_state.texture_storage),
	      "Failed to create texture_storage");
}

void create_entities(core::entity_state_ &entity_state,
                     am::scene_data_ &scene_data,
                     const std::vector<am::mesh_handle_> &mesh_handles) noexcept
{
	const int entity_count{
		static_cast<int>(scene_data.objects_data.ids.size())};

	// Construct entities, count instances, and fix instance_offsets
	for (int i{0}; i < entity_count; ++i)
	{
		const uint32_t model_handle_idx = scene_data.objects_data.ids[i];
		core::create_entity(entity_state,
		                    &(scene_data.objects_data.positions[i * 3]),
		                    &mesh_handles[model_handle_idx],
		                    tex_t{scene_data.objects_data.texture_map[i]});
	}
}

void reset_entity_state(core::entity_state_ &entity_state) noexcept
{
	entity_state.transform_storage.components.base = 0;
	entity_state.transform_storage.bookkeeping.base = 0;

	entity_state.mesh_storage.components.base = 0;
	entity_state.mesh_storage.bookkeeping.base = 0;

	entity_state.texture_storage.components.base = 0;
	entity_state.texture_storage.bookkeeping.base = 0;

	entity_state.count = 0;
}

} // namespace

// Hopefully returns prvalue
[[nodiscard]]
core::mesh_comp
core::create_mesh_comp(const am::mesh_handle_ *model_handle) noexcept
{
	core::mesh_comp mesh{};
	GOODERT((sizeof(core::mesh_comp) == sizeof(renderer::draw_command_)),
	        "Needs to match size");
	GOODERT((alignof(core::mesh_comp) == alignof(renderer::draw_command_)),
	        "Needs to match size");
	new (mesh.value) renderer::draw_command_{model_handle->index_count, 1,
	                                         model_handle->first_index,
	                                         model_handle->base_vertex, 0};
	return mesh;
}

void core::create_entity(core::entity_state_ &entity_state, const float pos[3],
                         const am::mesh_handle_ *model_handle,
                         const tex_t texture_idx) noexcept
{
	LOG("Add entity");
	GOODERT((entity_state.count < entity_state.capacity),
	        "Can't add more entities then capacity allows");

	// Entity count = id. Increase count after assigning.
	ecs::entity new_entity{static_cast<ecs::entity_id_t>(entity_state.count++)};

	// Create transform_comp in place of the arena. Then set the value of it
	// inplace with glm::mat4
	auto transform = ecs::add_raw(entity_state.transform_storage, new_entity,
	                              core::transform_comp{});
	new (transform->value) glm::mat4{1};

	*reinterpret_cast<glm::mat4 *>(transform->value) =
		glm::translate(glm::mat4{1}, glm::vec3{pos[0], pos[1], pos[2]});

	auto mesh =
		ecs::add_raw(entity_state.mesh_storage, new_entity, core::mesh_comp{});
	GOODERT((mesh != nullptr), "Mesh is nullptr");
	GOODERT((&mesh->value[0] != nullptr), "Mesh value is nullptr");
	new (mesh->value) core::mesh_comp{create_mesh_comp(model_handle)};

	ecs::add_raw(entity_state.texture_storage, new_entity,
	             core::texture_comp{.value = texture_idx});
}

void core::hide_entity(core::entity_state_ &entity_state,
                       ecs::entity *entity) noexcept
{
	LOG("Dirty dirty remove (hide)");

	GOODERT((entity->id >= 0 && entity->id < entity_state.count),
	        "Entity out of bounds, count: " << entity_state.count
	                                        << " e: " << entity->id);

	glm::mat4 *transform{};
	CHECK((ecs::get_component_chill(entity_state.transform_storage, *entity,
	                                sizeof(core::transform_comp),
	                                (void **)&transform)),
	      "Couldn't get transform comp");
	*transform = glm::mat4{0};

	renderer::draw_command_ *mesh{};
	CHECK(ecs::get_component_chill(entity_state.mesh_storage, *entity,
	                               sizeof(core::mesh_comp), (void **)&mesh),
	      "Failed getting mesh comp");
	mesh->instance_count = 0;

	tex_t *texture{};
	CHECK(ecs::get_component_chill(entity_state.texture_storage, *entity,
	                               sizeof(core::texture_comp),
	                               (void **)&texture),
	      "Failed getting tex comp");
	texture = 0;
}

void core::add_scene(MinE::engine_state_ *state,
                     const scene_input_ &scene_input,
                     scene_handle_ &out_handle) noexcept
{
	GOODERT((state->scenes_state.scenes.size <
	         state->scenes_state.scenes.max_scenes),
	        "Scenes would go over capacity, current size: "
	            << state->scenes_state.scenes.size
	            << " capacity: " << state->scenes_state.scenes.max_scenes);

	// Load scene
	CHECK(am::load_scene(scene_input.scene_path, state->am_state),
	      "Failed to load scene: " << scene_input.scene_path);

	const uint32_t new_scene_idx = state->scenes_state.scenes.size;
	core::scene_ &scene = state->scenes_state.scenes.data[new_scene_idx];

	// Create entity state
	create_entity_state(scene.entities, scene_input.max_entities);

	// Create entities
	{
		am::scene_data_ &scene_data = state->am_state.scenes.data.back();
		std::vector<am::mesh_handle_> &mesh_handles =
			state->am_state.mesh_handles;

		create_entities(scene.entities, scene_data, mesh_handles);
	}

	// Add to engine state
	// Get asset handle
	scene.am_handle.value =
		static_cast<decltype(core::am_scene_handle_::value)>(
			state->am_state.scenes.data.size() - 1);

	// Increase size
	++state->scenes_state.scenes.size;

	// All meshes that are rendered need an offset, even if it does't have
	// instances, or is base instance. Because, vert shader pulls it.
	const uint32_t nr_instance_offsets =
		(scene_input.max_entities + scene_input.max_instances);
	const uint32_t instance_cap = nr_instance_offsets * sizeof(glm::vec3);

	// Create and allocate GPU scene, matching the capacities of the entity
	// storages.
	renderer::scene_input_ rend_scene_inp{
		static_cast<uint32_t>(
			scene.entities.transform_storage.components.capacity),
		static_cast<uint32_t>(scene.entities.mesh_storage.components.capacity),
		static_cast<uint32_t>(
			scene.entities.texture_storage.components.capacity)};
	renderer::scene_ &new_rend_scene = scene.rend_data;
	renderer::create_scene(rend_scene_inp, new_rend_scene);

	core::upload_scene_data(scene);

	// Create and set out handle
	out_handle = core::scene_handle_{new_scene_idx};
}

void core::set_scene_from_file(MinE::engine_state_ *state,
                               const char *scene_file) noexcept
{
	const auto scene_idx = am::get_scene_idx(state->am_state, scene_file);
	const bool scene_not_loaded = (scene_idx == -1);

	core::scene_handle_ scene{};
	if (scene_not_loaded)
	{
		core::scene_input_ scene_input{scene_file, 100, 0};
		core::add_scene(state, scene_input, scene);
	}
	else
	{
		scene.index = static_cast<uint32_t>(scene_idx);
	}

	core::set_scene_from_handle(state, scene);
}

void core::set_scene_from_handle(MinE::engine_state_ *state,
                                 const scene_handle_ handle) noexcept
{
	// Set current scene to new scene
	state->scenes_state.current = handle;

	// Bind current scene's stuff
	core::scene_ &current_scene =
		state->scenes_state.scenes.data[state->scenes_state.current.index];

	renderer::scene_ &rend_scene = current_scene.rend_data;
	renderer::use_scene(rend_scene);
}

// void core::reload_current_scene(MinE::engine_state_ *state) noexcept
// {
// 	// Reload asset
// 	core::scene_ scene{};
// 	core::get_current_scene(state->scenes_state, scene);
// 	auto am_handle = am::scene_handle_{scene.am_handle.value};
// 	auto &file = am::get_scene_file(state->am_state, am_handle);
// 	auto &scene_data = am::get_scene(state->am_state, am_handle);
// 	am::reload_scene(scene_data, file);

// 	am::mesh_handles_ &model_handles = state->am_state.mesh_handles;

// 	reset_entity_state(scene.entities);

// 	create_entities(scene.entities, scene_data, model_handles);

// 	upload_scene_data(scene);
// }

void core::upload_scene_data(scene_ &scene) noexcept
{
	// -- Get entity storages
	ecs::storage &transform_storage = scene.entities.transform_storage;
	ecs::storage &mesh_storage = scene.entities.mesh_storage;
	ecs::storage &texture_storage = scene.entities.texture_storage;

	// -- Create rend scene info for upload: Begin
	renderer::uint_view_ tex_view{
		reinterpret_cast<tex_t *>(texture_storage.components.buffer),
		texture_storage.components.capacity};

	std::vector<uint32_t> transform_map{0, 1, 1, 2, 2};
	renderer::uint_view_ transform_map_view{
		&transform_map.front(),
		transform_map.size() * sizeof(uint32_t),
	};

	renderer::float_view models_matrices_view{
		.data = (float *)transform_storage.components.buffer,
		.bytes = transform_storage.components.base};

	renderer::command_view_ commands_view{
		reinterpret_cast<renderer::draw_command_ *>(
			mesh_storage.components.buffer),
		mesh_storage.components.base};

	renderer::scene_data_ rend_scene_data{tex_view, transform_map_view,
	                                      models_matrices_view, commands_view};

	// -- Upload the data
	renderer::upload_scene(rend_scene_data, scene.rend_data);
}

void write_help(std::ofstream &file, float numbers[3]) noexcept
{
	file << numbers[0] << "/";
	file << numbers[1] << "/";
	file << numbers[2];
}

bool core::write_scene(const char *const in_scene_file,
                       MinE::engine_state_ *state) noexcept
{
	std::ofstream file(in_scene_file, std::ios::out);
	const bool could_open = file.is_open();
	GOODERT((could_open), "Failed to open file");
	if (!could_open)
	{
		return false;
	}

	// What to write?
	// sid 0
	// sp x/y/z
	// gp x/y/z
	// 0 (mesh_idx) (texture_idx) x/y/z

	core::scene_ scene{};
	core::get_current_scene(state->scenes_state, scene);
	auto &am_scene = am::get_scene(state->am_state,
	                               am::scene_handle_{scene.am_handle.value});

	file << "sid 0\n";
	file << "sp ";
	write_help(file, am_scene.start_pos);
	file << "\n";
	file << "gp ";
	write_help(file, am_scene.goal_pos);
	file << "\n";

	for (size_t i{0}; i < am_scene.objects_data.ids.size(); ++i)
	{
		const ecs::entity entity{(uint32_t)i};

		glm::mat4 *transform{};
		ecs::get_component_chill(scene.entities.transform_storage, entity,
		                         sizeof(core::transform_comp),
		                         (void **)&transform);

		renderer::draw_command_ *mesh{};
		ecs::get_component_chill(scene.entities.mesh_storage, entity,
		                         sizeof(core::mesh_comp), (void **)&mesh);

		uint32_t *texture{};
		ecs::get_component_chill(scene.entities.texture_storage, entity,
		                         sizeof(core::texture_comp), (void **)&texture);

		// As of writing (aaagh), entities are hidden instead of removed. So, to
		// not render the "removed" entities when loading this scene again,
		// don't write them to disk.
		const bool entity_has_been_removed = (mesh->instance_count == 0);
		if (entity_has_been_removed)
		{
			continue;
		}

		file << "o " << am_scene.objects_data.ids[i] << " " << *texture << " ";

		write_help(file, reinterpret_cast<float *>(&((*transform)[3][0])));
		file << "\n";
	}

	file.close();

	return true;
}

void core::get_current_scene(scenes_ &scenes, scene_ &out_scene) noexcept
{
	out_scene = scenes.scenes.data[scenes.current.index];
}

void core::upload_models(MinE::engine_state_ *state,
                         const am::mesh_data_ *mesh_data) noexcept
{
	for (auto &model_file : state->am_state.model_files)
	{
		model_file.is_dirty = false;
	}

	renderer::float_view vertices{
		.data =
			(decltype(renderer::float_view::data))mesh_data->vertices.data(),
		.bytes = mesh_data->vertices_bytes};
	renderer::uint_view_ indices{
		.data = (decltype(renderer::uint_view_::data))mesh_data->indices.data(),
		.bytes = mesh_data->indices_bytes};

	constexpr const uint32_t offsets = 0;
	renderer::upload_meshes(state->rend_state, offsets, vertices, offsets,
	                        indices);
}

void core::upload_models_from_disk(MinE::engine_state_ *state,
                                   const char *const files[],
                                   const uint32_t file_count) noexcept
{
	am::mesh_data_ mesh_data{};
	LOG("About to load models");
	am::load_models(files, file_count, mesh_data, state->am_state);

	std::vector<rect_> bounding_boxes(state->am_state.mesh_handles.size());
	for (uint32_t i{0}; i < state->am_state.mesh_handles.size(); ++i)
	{
		const auto &mesh_handle = state->am_state.mesh_handles[i];
		bounding_boxes[i] =
			sceneGraph::get_aabb(&mesh_data.vertices[mesh_handle.base_vertex],
		                         mesh_handle.vertex_count);
	}

	// Problems with calling rend::create_world here
	// 1. Objects haven't been placed/created in the world as this is where we
	// are loading them.
	//
	// What do we need from here?
	// 1. aabbs.

	// Do we want to upload models right away after?
	//

	// Transform array, e per model
	// Transform Map, mesh to model transform
	// Nr Unique meshes
	// Nr Mesh instances
	// Nr Model instances
	const size_t model_instances = state->am_state.model_handles.size();
	const size_t unique_meshes = state->am_state.mesh_handles.size();

	// const size_t mesh_instances = state->am_state.

	LOG("Loaded models, about to upload them");
	core::upload_models(state, &mesh_data);
	LOG("Uploaded models, np");
}

void core::upload_textures(MinE::engine_state_ *state, const char *textures[],
                           const uint32_t texture_count) noexcept
{
	std::vector<const unsigned char *> texures_data(texture_count);
	am::load_textures(state->am_state, textures, texture_count,
	                  &texures_data.front());

	renderer::upload_textures(state->rend_state.tex_storage, 0,
	                          &texures_data.front(), texture_count);

	am::free_textures(&texures_data.front(), texture_count);
}

void core::upload_assets(MinE::engine_state_ *state,
                         const char *const model_files[],
                         const uint32_t model_count,
                         const char *const textures[],
                         const uint32_t texture_count) noexcept
{
	// Models
	am::mesh_data_ mesh_data{};
	LOG("About to load models");
	am::load_models(model_files, model_count, mesh_data, state->am_state);

	LOG("Loaded models, about to upload them");
	core::upload_models(state, &mesh_data);
	LOG("Uploaded models, np");

	// Textures. Free at end of function
	std::vector<const unsigned char *> texures_data(texture_count);
	am::load_textures(state->am_state, textures, texture_count,
	                  &texures_data.front());

	renderer::upload_textures(state->rend_state.tex_storage, 0,
	                          &texures_data.front(), texture_count);

	// --- Rend
	const size_t nr_unique_meshes = state->am_state.mesh_handles.size();
	LOG("Unique meshes: " << nr_unique_meshes);

	std::vector<rect_> bounding_boxes(nr_unique_meshes);
	std::vector<uint32_t> transform_map(nr_unique_meshes);
	std::vector<renderer::draw_command_> draw_commands(nr_unique_meshes);

	size_t model_handle_idx = 0;
	size_t model_mesh_count = 0;
	for (uint32_t i{0}; i < state->am_state.mesh_handles.size(); ++i)
	{
		const auto &mesh_handle = state->am_state.mesh_handles[i];

		// Bounding box
		bounding_boxes[i] =
			sceneGraph::get_aabb(&mesh_data.vertices[mesh_handle.base_vertex],
		                         mesh_handle.vertex_count);

		// Transform map
		const am::model_handle_ &model_handle =
			state->am_state.model_handles[model_handle_idx];

		transform_map[i] = model_handle_idx;

		++model_mesh_count;
		if (model_mesh_count >= model_handle.mesh_count)
		{
			model_mesh_count = 0;
			++model_handle_idx;
		}

		// Draw commands
		draw_commands[i] = {mesh_handle.index_count, 1, mesh_handle.first_index,
		                    mesh_handle.base_vertex, i};

		LOG("eoloop");
	}

	const size_t model_instances = state->am_state.model_handles.size();

	LOG("Create world");
	// rend::create_world(&mesh_data.vertices.front(),
	// mesh_data.vertices.size(),
	//                    &mesh_data.indices.front(), mesh_data.indices.size(),
	//                    nr_unique_meshes, nr_unique_meshes, model_instances,
	//                    &transform_map.front(), &bounding_boxes.front(),
	//                    &draw_commands.front(), texture_count,
	//                    &texures_data.front(), out_world);

	LOG("Free textures");
	am::free_textures(&texures_data.front(), texture_count);

	LOG("Upload assets done");
}

void core::delete_scenes(scenes_ *scenes) noexcept
{
	for (uint32_t i{0}; i < scenes->scenes.size; ++i)
	{
		scene_ &scene = scenes->scenes.data[i];
		delete_entity_state(&scene.entities);
		scene.am_handle.value = 0;
		renderer::delete_scene(&scene.rend_data);
	}

	scenes->current.index = 0;
	scenes->scenes.size = 0;
	scenes->scenes.max_scenes = 0;
}

void core::delete_entity_state(entity_state_ *ent_state) noexcept
{
	LOG("Destroying ent state!");
	CHECK(ecs::destroy_storage(ent_state->transform_storage),
	      "Failed to destroy transform storage");
	CHECK(ecs::destroy_storage(ent_state->mesh_storage),
	      "FFailed to destroy mesh storage");
	CHECK(ecs::destroy_storage(ent_state->texture_storage),
	      "Failed to destroy textuer storage");
}

void core::create_entity_state_copy(entity_state_ *src,
                                    entity_state_ &out_copy) noexcept
{
	out_copy.capacity = src->capacity;
	out_copy.count = src->count;

	CHECK(ecs::create_copy(&src->transform_storage,
	                       sizeof(core::transform_comp),
	                       out_copy.transform_storage),
	      "Failed to copy transform storage");
	CHECK(ecs::create_copy(&src->mesh_storage, sizeof(core::mesh_comp),
	                       out_copy.mesh_storage),
	      "Failed to copyt mesh storage");
	CHECK(ecs::create_copy(&src->texture_storage, sizeof(core::texture_comp),
	                       out_copy.texture_storage),
	      "Failed to copy texture storage");
}

void core::create_scenes_state_copy(scenes_ *src, scenes_ &out_copy) noexcept
{
	out_copy.current = src->current;

	out_copy.scenes.max_scenes = src->scenes.max_scenes;
	out_copy.scenes.size = src->scenes.size;

	// Copy all the scene data
	for (uint32_t i{0}; i < src->scenes.size; ++i)
	{
		const bool is_allocated =
			(out_copy.scenes.data[i]
		         .entities.transform_storage.components.capacity != 0);
		if (is_allocated)
		{
			LOG("Copy has allocated mem, deleting it before creating new "
			    "entity state");
			delete_entity_state(&out_copy.scenes.data[i].entities);
		}

		LOG("Creating new entity state");
		core::create_entity_state_copy(&src->scenes.data[i].entities,
		                               out_copy.scenes.data[i].entities);

		out_copy.scenes.data[i].am_handle = src->scenes.data[i].am_handle;

		if (is_allocated)
		{
			LOG("Deleting scene before creating a copy");
			renderer::delete_scene(&out_copy.scenes.data[i].rend_data);
		}

		renderer::create_scene_copy(&src->scenes.data[i].rend_data,
		                            out_copy.scenes.data[i].rend_data);
	}
}

void core::create_copy_state(MinE::engine_state_ *src,
                             MinE::engine_state_ &out_copy) noexcept
{
	platform::copy_state(&out_copy.pf_state, &src->pf_state);

	am::copy_state(&out_copy.am_state, &src->am_state);

	renderer::copy_state(&out_copy.rend_state, &src->rend_state);

	core::create_scenes_state_copy(&src->scenes_state, out_copy.scenes_state);

	out_copy.game_callbacks = src->game_callbacks;

	src->game_callbacks->f_copy_user_state(out_copy.user_state,
	                                       src->user_state);

#ifdef EDITOR
	out_copy.E_editor_state = src->E_editor_state;
#endif
}

void core::save_state(MinE::engine_state_ *state) noexcept
{
	create_copy_state(state, *state->save_state.state);
	state->save_state.alive = true;
}

void core::use_saved_state(MinE::engine_state_ *state) noexcept
{
	if (!state->save_state.alive)
	{
		LOG("No saved state available, ignoring command");
		return;
	}

	create_copy_state(state->save_state.state, *state);
	core::set_scene_from_handle(state, state->scenes_state.current);

	platform::set_time(state->pf_state.timer.tick_time);
}

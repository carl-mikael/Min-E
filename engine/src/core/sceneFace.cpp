#include "sceneFace.h"
#include "../assetManager.h"
#include "../macros.h"
#include "../minE.h"
#include "../renderer/renderer.h"
#include "../util/ecs.h"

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

void reset_entity_state(core::entity_state_ &entity_state) noexcept
{
	m_transform_storage(entity_state).components.base = 0;
	m_transform_storage(entity_state).bookkeeping.base = 0;

	m_mesh_storage(entity_state).components.base = 0;
	m_mesh_storage(entity_state).bookkeeping.base = 0;

	m_texture_storage(entity_state).components.base = 0;
	m_texture_storage(entity_state).bookkeeping.base = 0;

	entity_state.count = 0;
}

void create_entities(core::entity_state_ &entity_state,
                     am::scene_data_ &scene_data,
                     const am::model_handles_ &model_handles) noexcept
{
	const int entity_count{
		static_cast<int>(scene_data.objects_data.ids.size())};

	// Construct entities, count instances, and fix instance_offsets
	for (int i{0}; i < entity_count; ++i)
	{
		const uint32_t model_handle_idx = scene_data.objects_data.ids[i];
		core::create_entity(entity_state,
		                    &(scene_data.objects_data.positions[i * 3]),
		                    &model_handles.handles[model_handle_idx],
		                    tex_t{scene_data.objects_data.texture_map[i]});
	}
}

} // namespace

// Hopefully returns prvalue
[[nodiscard]]
core::mesh_comp
core::create_mesh_comp(const am::model_handle *model_handle) noexcept
{
	core::mesh_comp mesh{};
	GOODERT((sizeof(core::mesh_comp) == sizeof(renderer::draw_command)),
	        "Needs to match size");
	GOODERT((alignof(core::mesh_comp) == alignof(renderer::draw_command)),
	        "Needs to match size");
	new (mesh.value) renderer::draw_command{model_handle->index_count, 1,
	                                        model_handle->first_index,
	                                        model_handle->base_vertex, 0};
	return mesh;
}

void core::create_entity(core::entity_state_ &entity_state, const float pos[3],
                         const am::model_handle *model_handle,
                         const tex_t texture_idx) noexcept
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

	*reinterpret_cast<glm::mat4 *>(transform->value) =
		glm::translate(glm::mat4{1}, glm::vec3{pos[0], pos[1], pos[2]});

	auto mesh = ecs::add_raw(
		*reinterpret_cast<ecs::storage *>(entity_state.mesh_storage.mem),
		new_entity, core::mesh_comp{});
	GOODERT((mesh != nullptr), "Mesh is nullptr");
	GOODERT((&mesh->value[0] != nullptr), "Mesh value is nullptr");
	new (mesh->value) core::mesh_comp{create_mesh_comp(model_handle)};

	ecs::add_raw(
		*reinterpret_cast<ecs::storage *>(entity_state.texture_storage.mem),
		new_entity, core::texture_comp{.value = texture_idx});
}

void core::hide_entity(core::entity_state_ &entity_state,
                       ecs::entity *entity) noexcept
{
	LOG("Dirty dirty remove (hide)");

	GOODERT((entity->id >= 0 && entity->id < entity_state.count),
	        "Entity out of bounds, count: " << entity_state.count
	                                        << " e: " << entity->id);

	glm::mat4 *transform{};
	CHECK((ecs::get_component_chill(m_transform_storage(entity_state), *entity,
	                                sizeof(core::transform_comp),
	                                (void **)&transform)),
	      "Couldn't get transform comp");
	*transform = glm::mat4{0};

	renderer::draw_command *mesh{};
	CHECK(ecs::get_component_chill(m_mesh_storage(entity_state), *entity,
	                               sizeof(core::mesh_comp), (void **)&mesh),
	      "Failed getting mesh comp");
	mesh->instance_count = 0;

	tex_t *texture{};
	CHECK(ecs::get_component_chill(m_texture_storage(entity_state), *entity,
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
	CHECK(am::load_scene(scene_input.scene_path, *state->am_state),
	      "Failed to load scene: " << scene_input.scene_path);

	am::scene_data_ &scene_data = state->am_state->scenes.data.back();
	am::model_handles_ &model_handles = state->am_state->model_handles;

	uint32_t new_scene_idx = state->scenes_state.scenes.size;
	core::scene_ &scene = state->scenes_state.scenes.data[new_scene_idx];

	// Create entity state
	create_entity_state(scene.entities, scene_input.max_entities);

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

	// All meshes that are rendered need an offset, even if it does't have
	// instances, or is base instance. Because, vert shader pulls it.
	const uint32_t nr_instance_offsets =
		(scene_input.max_entities + scene_input.max_instances);
	const uint32_t instance_cap = nr_instance_offsets * sizeof(glm::vec3);

	// Create offsets, only zeros
	// std::vector<glm::vec3> instance_offsets(nr_instance_offsets,
	// glm::vec3{0});

	// Create and allocate GPU scene, matching the capacities of the entity
	// storages.
	renderer::scene_input_ rend_scene_inp{
		static_cast<uint32_t>(transform_storage->components.capacity),
		static_cast<uint32_t>(mesh_storage.components.capacity),
		static_cast<uint32_t>(texture_storage.components.capacity),
		instance_cap};
	renderer::scene_ &new_rend_scene = scene.rend_data;
	renderer::create_scene(rend_scene_inp, new_rend_scene);

	core::upload_scene_data(scene);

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
		core::scene_input_ scene_input{scene_file, 100, 0};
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
	renderer::use_scene(state->rend_state, rend_scene);
	// renderer::use_texture_map(rend_scene.tex_map);
	// renderer::use_matrices(rend_scene.model_matrices);
	// renderer::use_draw_commands(rend_scene.commands);
	// renderer::use_instance_offsets(state->rend_state,
	//                                rend_scene.instance_offsets);
}

void core::reload_current_scene(MinE::engine_state_ *state) noexcept
{
	// Reload asset
	auto &scene = core::get_current_scene(state->scenes_state);
	auto am_handle = am::scene_handle_{scene.am_handle.value};
	auto &file = am::get_scene_file(*state->am_state, am_handle);
	auto &scene_data = am::get_scene(*state->am_state, am_handle);
	am::reload_scene(scene_data, file);

	am::model_handles_ &model_handles = state->am_state->model_handles;

	reset_entity_state(scene.entities);

	create_entities(scene.entities, scene_data, model_handles);

	upload_scene_data(scene);
}

void core::upload_scene_data(scene_ &scene) noexcept
{
	// -- Get entity storages
	ecs::storage *transform_storage =
		reinterpret_cast<ecs::storage *>(scene.entities.transform_storage.mem);

	ecs::storage &mesh_storage =
		*reinterpret_cast<ecs::storage *>(scene.entities.mesh_storage.mem);

	ecs::storage &texture_storage =
		*reinterpret_cast<ecs::storage *>(scene.entities.texture_storage.mem);

	// -- Create rend scene info for upload: Begin
	renderer::uint_view_ tex_view{
		reinterpret_cast<tex_t *>(texture_storage.components.buffer),
		texture_storage.components.capacity};

	renderer::float_view models_matrices_view{
		.data = (float *)transform_storage->components.buffer,
		.bytes = transform_storage->components.base};

	renderer::command_view_ commands_view{
		reinterpret_cast<renderer::draw_command *>(
			mesh_storage.components.buffer),
		mesh_storage.components.base};

	// TEMP BEGIN: Reupload inst offsets. This should be saved somewhere
	// instead.
	LOG("ERROR! TEMP: uploading instance offsets");
	const size_t nr_instance_offsets =
		(mesh_storage.bookkeeping.capacity / sizeof(decltype(ecs::entity::id)));
	const size_t instance_cap = nr_instance_offsets * sizeof(glm::vec3);
	// Create offsets, only zeros
	std::vector<glm::vec3> instance_offsets(nr_instance_offsets, glm::vec3{0});
	renderer::float_view instance_offsets_view{
		glm::value_ptr(instance_offsets.front()), instance_cap};
	// TEMP END

	renderer::scene_data_ rend_scene_data{tex_view, models_matrices_view,
	                                      commands_view, instance_offsets_view};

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

	auto &scene = core::get_current_scene(state->scenes_state);
	auto &am_scene = am::get_scene(*state->am_state,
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
		ecs::get_component_chill(m_transform_storage(scene.entities), entity,
		                         sizeof(core::transform_comp),
		                         (void **)&transform);

		renderer::draw_command *mesh{};
		ecs::get_component_chill(m_mesh_storage(scene.entities), entity,
		                         sizeof(core::mesh_comp), (void **)&mesh);

		uint32_t *texture{};
		ecs::get_component_chill(m_texture_storage(scene.entities), entity,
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

void core::upload_models(MinE::engine_state_ *state,
                         const am::models_data *models_data) noexcept
{
	for (auto &model : state->am_state->model_files)
	{
		model.is_dirty = false;
	}

	renderer::float_view vertices{
		.data =
			(decltype(renderer::float_view::data))models_data->vertices.data(),
		.bytes = models_data->bytes.vertices_size};
	renderer::uint_view_ indices{
		.data =
			(decltype(renderer::uint_view_::data))models_data->indices.data(),
		.bytes = models_data->bytes.indices_size};

	constexpr const uint32_t offsets = 0;
	renderer::upload_models(state->rend_state, offsets, vertices, offsets,
	                        indices);
}

void core::upload_models_from_disk(MinE::engine_state_ *state,
                                   const char *const files[],
                                   const uint32_t file_count) noexcept
{
	am::models_data models_data{};
	am::load_models(files, file_count, models_data, *state->am_state);
	core::upload_models(state, &models_data);
}

void core::load_textures(MinE::engine_state_ *state, const char *textures[],
                         const uint32_t texture_count) noexcept
{
	std::vector<const unsigned char *> texures_data(texture_count);
	am::load_textures(*state->am_state, textures, texture_count,
	                  &texures_data.front());

	renderer::upload_textures(state->rend_state.tex_storage, 0,
	                          &texures_data.front(), texture_count);

	am::free_textures(&texures_data.front(), texture_count);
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
	CHECK(ecs::destroy_storage(m_transform_storage(*ent_state)),
	      "Failed to destroy transform storage");
	CHECK(ecs::destroy_storage(m_mesh_storage(*ent_state)),
	      "FFailed to destroy mesh storage");
	CHECK(ecs::destroy_storage(m_texture_storage(*ent_state)),
	      "Failed to destroy textuer storage");
}

void core::create_entity_state_copy(entity_state_ *src,
                                    entity_state_ &out_copy) noexcept
{
	CHECK(ecs::create_copy(&m_transform_storage(*src),
	                       sizeof(core::transform_comp),
	                       m_transform_storage(out_copy)),
	      "Failed to copy transform storage");
	CHECK(ecs::create_copy(&m_mesh_storage(*src), sizeof(core::mesh_comp),
	                       m_mesh_storage(out_copy)),
	      "Failed to copyt mesh storage");
	CHECK(ecs::create_copy(&m_texture_storage(*src), sizeof(core::texture_comp),
	                       m_texture_storage(out_copy)),
	      "Failed to copy texture storage");
	CHECK(ecs::create_copy(&m_transform_storage(*src),
	                       sizeof(core::transform_comp),
	                       m_transform_storage(out_copy)),
	      "Failed to copy transform storage");
	CHECK(ecs::create_copy(&m_mesh_storage(*src), sizeof(core::mesh_comp),
	                       m_mesh_storage(out_copy)),
	      "Failed to copyt mesh storage");
	CHECK(ecs::create_copy(&m_texture_storage(*src), sizeof(core::texture_comp),
	                       m_texture_storage(out_copy)),
	      "Failed to copy texture storage");
}

void core::create_scenes_state_copy(scenes_ *src, scenes_ &out_copy) noexcept
{
	// out_copy.scenes = src->scenes;
	out_copy.scenes.max_scenes = src->scenes.max_scenes;
	out_copy.scenes.size = src->scenes.size;

	// Copy all the scene data
	for (uint32_t i{0}; i < src->scenes.size; ++i)
	{
		core::create_entity_state_copy(&src->scenes.data[i].entities,
		                               out_copy.scenes.data[i].entities);

		out_copy.scenes.data[i].am_handle = src->scenes.data[i].am_handle;

		renderer::create_scene_copy(&src->scenes.data[i].rend_data,
		                            out_copy.scenes.data[i].rend_data);
	}

	// LOG("Copying scenes data with size: " << src->scenes.size);
	// std::memcpy(dst->scenes.data, src->scenes.data, src->scenes.size);
	out_copy.current = src->current;
}

void core::move_entity_state(entity_state_ *dst, entity_state_ *src) noexcept
{
	dst->capacity = src->capacity;
	dst->count = src->count;

	ecs::copy_storage(&m_transform_storage(*dst), &m_transform_storage(*src));
	ecs::copy_storage(&m_mesh_storage(*dst), &m_mesh_storage(*src));
	ecs::copy_storage(&m_texture_storage(*dst), &m_texture_storage(*src));
}

void core::move_scenes(scenes_ *dst, scenes_ *src) noexcept
{
	dst->scenes.max_scenes = src->scenes.max_scenes;

	// Copy all the scene data
	for (uint32_t i{0}; i < src->scenes.size; ++i)
	{
		// dst->scenes.data[i].entities;
		core::move_entity_state(&dst->scenes.data[i].entities,
		                        &src->scenes.data[i].entities);

		dst->scenes.data[i].am_handle = src->scenes.data[i].am_handle;

		// @TODO COPY SCENE REND DATA
		LOG("@TODO COPY SCENE REND DATA");
		renderer::move_scene(&dst->scenes.data[i].rend_data,
		                     &src->scenes.data[i].rend_data);
	}

	// LOG("Copying scenes data with size: " << src->scenes.size);
	// std::memcpy(dst->scenes.data, src->scenes.data, src->scenes.size);
	dst->current = src->current;
	dst->scenes.size = src->scenes.size;
}

void move_state(MinE::engine_state_ *dst, MinE::engine_state_ *src) noexcept
{
	platform::copy_state(&dst->pf_state, &src->pf_state);
	am::copy_state(dst->am_state, src->am_state);
	LOG("Can't dereference a void pointer, so can't copy game state, @TODO: "
	    "make user provide copy function for state");

	// renderer::move_state(&dst->rend_state, &src->rend_state);

	core::move_scenes(&dst->scenes_state, &src->scenes_state);

	src->game_callbacks->move_user_state_func(dst->user_state, src->user_state);
	// dst->user_state = src->user_state;

	// LOG("Copying game callbacks");
	// *dst->game_callbacks = *src->game_callbacks;

#ifdef EDITOR
	// LOG("Copying editor state");
	// *dst->E_editor_state = *src->E_editor_state;
#endif
}

void core::delete_state(MinE::engine_state_ *state) noexcept
{
	LOG("Deleting state");
	if (state->saved_state != nullptr)
	{
		// @TODO delete what's init first
		// LOG("THIS LEAKS IF YOU DON'T DELETE WHAT'S IN IT FIRST");
		delete_state(state->saved_state);
		delete state->saved_state;
		state->saved_state = nullptr;
	}

	if (state->user_state != nullptr)
	{
		state->game_callbacks->destroy_user_state_func(state);
		state->user_state = nullptr;
	}
	// platform::delete_state(&state->pf_state);
	// am::delete_state(state->am_state);
	// core::delete_scenes(&state->scenes_state);
	// LOG("@TODO: CALL DELETE FUNCTIONS ON EVERYHNTNG THAT'S IN ENGINE
	// STATET"); Only delete mem that's owned. It should del itself. delete
	// state; state = nullptr;
}

void core::create_copy_state(MinE::engine_state_ *src,
                             MinE::engine_state_ &out_copy) noexcept
{
	LOG("Using platform copy state in create copy state");
	platform::copy_state(&out_copy.pf_state, &src->pf_state);

	LOG("Using am copy state in create copy state");
	am::copy_state(out_copy.am_state, src->am_state);

	LOG("Calling user state copy func");
	out_copy.user_state = src->game_callbacks->user_state_copy_func(src);

	core::create_scenes_state_copy(&src->scenes_state, out_copy.scenes_state);

	LOG("Copying game callbacks");
	out_copy.game_callbacks = src->game_callbacks;

#ifdef EDITOR
	LOG("Copying editor state");
	out_copy.E_editor_state = src->E_editor_state;
#endif
}

void core::save_state(MinE::engine_state_ *state) noexcept
{
	if (state->saved_state != nullptr)
	{
		delete_state(state->saved_state);
	}

	state->saved_state = new MinE::engine_state_{*state};
	create_copy_state(state, *state->saved_state);
	// 	*state->saved_state->am_state = *state->am_state;
	// 	LOG("Can't dereference a void pointer, so can't copy game state, @TODO:
	// " 	    "make user provide copy function for state");

	// 	LOG("Copying game callbacks");
	// 	*state->saved_state->game_callbacks = *state->game_callbacks;

	// #ifdef EDITOR
	// 	LOG("Copying editor state");
	// 	*state->saved_state->E_editor_state = *state->E_editor_state;
	// #endif
}

void core::use_saved_state(MinE::engine_state_ *state) noexcept
{
	// GOODERT((state->saved_state != nullptr), "Saved state is nullptr");
	if (state->saved_state == nullptr)
	{
		LOG("No saved state available, ignoring command");
		return;
	}

	move_state(state, state->saved_state);
	core::set_scene(state, state->scenes_state.current);
	LOG("NOT DELETING SAVED STATE");
	// delete_state(state->saved_state);

	platform::set_time(state->pf_state.timer.tick_time);
}

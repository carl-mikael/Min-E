#include "editor.h"
#include "assetManager.h"
#include "input/input.h"
#include "macros.h"
#include "minE.h"
#include "util/ecs.h"
#include <glad/glad.h>
#include <vector>

#include "bindInputs.h"
#include "eImGui.h"

// #define m_es(state) /*Get a ref to E_editor_state */                           \
// 	(*static_cast<editor::editor_state_ *>(state->E_editor_state))

// #define m_selected_entity(editor_state)                                        \
// 	(*reinterpret_cast<ecs::entity *>(                                         \
// 		(*static_cast<editor::editor_state_ *>(editor_state)).selected.mem))

namespace
{

constexpr const char written_scene_path[] = "asset/scene/written.sid";

bool select_entity(MinE::engine_state_ *state, const int32_t new_id) noexcept
{
	if (new_id < 0 ||
	    new_id >= (int32_t)core::get_current_scene(state->scenes_state)
	                  .entities.count)
	{
		LOG("Tried scrolling uob");
		return false;
	}

	auto &editor_state = *state->E_editor_state;
	editor_state.selected_entity = new_id;
	editor_state.current_mesh_idx = -1;
	editor_state.current_texture_idx = -1;
	LOG("New selected entity: " << editor_state.selected_entity);
	return true;
}

} // namespace

void editor::init(MinE::engine_state_ *state) noexcept
{
	LOG("Begin init");
	editor::imgui_init(&state->pf_state.window);

	LOG("Binding input");
	editor::bind_inputs(((editor_state_ *)state->E_editor_state)->inp_owner);

	// Record game mouse pos so we can set it back when toggling to game, so the
	// game doesn't get a delta from the mouse movement in the editor
	editor_state_::mouse_pos_ mp{};
	platform::get_cursor_pos(state->pf_state.window, mp.x, mp.y);
	state->E_editor_state->game_mouse_pos = mp;
	state->E_editor_state->mouse_pos = mp;

	platform::set_cursor_mode(state->pf_state.window,
	                          platform::cursor_mode::Normal);
}

void editor::update(MinE::engine_state_ *state) noexcept
{
	auto &editor_s = *state->E_editor_state;
	platform::get_cursor_pos(state->pf_state.window, editor_s.mouse_pos.x,
	                         editor_s.mouse_pos.y);

	// Only update imgui if we aren't playing
	if (!editor_s.is_playing)
	{
		editor::imgui_update_begin(state);
	}

	// Always pull input
	input::action_owner &editor_inp_owner =
		*((editor_state_ *)state->E_editor_state)->inp_owner;

	auto editor_dirt_inp_states = input::get_dirty_actions(editor_inp_owner);

	for (auto &action_data : editor_dirt_inp_states)
	{
		switch (action_data.action)
		{
		case (input::state_idx)editor::input_state::Quit:
		{
			LOG("Queueing close");
			platform::qclose(state->pf_state.window);
		}
		break;

		case (input::state_idx)editor::input_state::ToggleLineMode:
		{
			LOG("ToggleLineMode");
			editor_s.is_line_mode = !editor_s.is_line_mode;
			glPolygonMode(GL_FRONT_AND_BACK,
			              editor_s.is_line_mode ? GL_LINE : GL_FILL);
		}
		break;

		case (input::state_idx)editor::input_state::ToggleEditorMode:
		{
			LOG("Toggle editor/game");
			// If you were playing, record the mouse pos
			if (editor_s.is_playing)
			{
				editor_s.game_mouse_pos = editor_s.mouse_pos;
			}

			editor_s.is_playing = !editor_s.is_playing;
			platform::set_cursor_mode(state->pf_state.window,
			                          editor_s.is_playing
			                              ? platform::cursor_mode::Hidden
			                              : platform::cursor_mode::Normal);
		}
		break;

		case (input::state_idx)editor::input_state::ToggleScene:
		{
			LOG("Toggle scene!");
			uint32_t new_scene_idx =
				state->scenes_state.current.index == 0u ? 1u : 0u;
			if (state->scenes_state.scenes.size <= new_scene_idx)
			{
				LOG("This scene isn't loaded, ignoring command. You could load "
				    "it on '2'");
				break;
			}

			core::set_scene(state, core::scene_handle_{new_scene_idx});
			select_entity(state, 0);
		}
		break;

		case (input::state_idx)editor::input_state::FirstScene:
		{
			LOG("Using hardcoded file path for first scene");
			constexpr char second_scene_file[] = "asset/scene/start_up.sid";
			core::set_scene(state, second_scene_file);
			select_entity(state, 0);
		}
		break;

		case (input::state_idx)editor::input_state::SecondScene:
		{
			LOG("Using hardcoded file path for second scene");
			constexpr char second_scene_file[] = "asset/scene/scene2.sid";
			core::set_scene(state, second_scene_file);
			select_entity(state, 0);
		}
		break;

		case (input::state_idx)editor::input_state::AddEntity:
		{
			auto &current_scene = core::get_current_scene(state->scenes_state);

			// Create asset data
			auto &am_scene =
				am::get_scene(state->am_state,
			                  am::scene_handle_{current_scene.am_handle.value});

			am::mesh_id_t model_idx{0};
			am_scene.objects_data.ids.push_back(model_idx);
			am_scene.objects_data.instance_counts.push_back(1);
			// Yea maybe this wasn't so smart huh. Storing the positions as
			// seperate floats. This represents add(glm::vec3{0})
			am_scene.objects_data.positions.push_back(0);
			am_scene.objects_data.positions.push_back(0);
			am_scene.objects_data.positions.push_back(0);

			am_scene.objects_data.texture_map.push_back(0);

			// Get handle
			const am::model_handle &model_handle =
				state->am_state.model_handles.handles[model_idx];
			float pos[3]{0, 0, 0};
			core::create_entity(current_scene.entities, pos, &model_handle, 0);
			auto &scene = core::get_current_scene(state->scenes_state);
			core::upload_scene_data(scene);

			// Select newly created entity
			select_entity(state, (int32_t)(current_scene.entities.count - 1));
		}
		break;

		case (input::state_idx)editor::input_state::RemoveEntity:
		{
			auto &scene = core::get_current_scene(state->scenes_state);
			if (scene.entities.count == 0)
			{
				LOG("No entities left to remove");
				break;
			}

			if (editor_s.selected_entity == -1)
			{
				LOG("Can't remove when no entity is selected");
				continue;
			}

			ecs::entity ecs_entity{(uint32_t)editor_s.selected_entity};
			core::hide_entity(scene.entities, &ecs_entity);

			// -- Begin: This doesn't work because they just
			// become hidden and don't move in mem
			// --scene.entities.count;
			// If we removed the last element and we still have at least one
			// entity left, select the new last entity
			// if (m_selected_entity(state->E_editor_state).id ==
			//         scene.entities.count &&
			//     scene.entities.count != 0)
			// {
			// 	LOG("Selected entity was last, make new selected the new last "
			// 	    "entity, so selected entity isn't uob");
			// 	--m_selected_entity(state->E_editor_state).id;
			// }
			// -- End

			core::upload_scene_data(scene);
		}
		break;

		case (input::state_idx)editor::input_state::ScrollEntity:
		{
			const int32_t dir = action_data.value;
			if (dir == 0)
			{
				break;
			}

			LOG("Dir: " << dir);
			const int32_t new_id = (editor_s.selected_entity + dir);
			select_entity(state, new_id);
		}
		break;

		case (input::state_idx)editor::input_state::ScrollMesh:
		{
			const int32_t dir = action_data.value;
			if (dir == 0)
			{
				break;
			}

			if (editor_s.selected_entity == -1)
			{
				LOG("Can't scroll mesh when no entity is selected");
				continue;
			}

			LOG("Comp dir: " << dir);
			// Yea this shits about to explode any minute, just like everything
			// else hahah, gl xd
			// auto &entity = m_selected_entity(state->E_editor_state);
			auto &scene = core::get_current_scene(state->scenes_state);
			// state->am_state->scenes
			am::scene_data_ &scene_data = am::get_scene(
				state->am_state, am::scene_handle_{scene.am_handle.value});

			GOODERT(((size_t)editor_s.selected_entity <
			         scene_data.objects_data.ids.size()),
			        "You need to add new objects_data if you want to get it on "
			        "a new entity bud");

			auto mesh_idx =
				scene_data.objects_data.ids[editor_s.selected_entity];
			// Resetting this to -1 when switching to a new entity
			const uint32_t old_idx = (editor_s.current_mesh_idx == -1)
			                             ? mesh_idx
			                             : (int32_t)editor_s.current_mesh_idx;
			const auto new_idx = (old_idx + dir);
			auto &model_handles = am::get_model_handles(state->am_state);
			if (new_idx < 0 || new_idx >= model_handles.size())
			{
				LOG("Tried scrolling mesh uob");
				break;
			}

			LOG("Old idx: " << mesh_idx << " New idx: " << new_idx);

			// Update curent mesh idx for next walk
			editor_s.current_mesh_idx = new_idx;

			// Update the data. Changing the "loaded asset". Because, how else
			// would the scene write function know what to write? Could do a
			// search..
			scene_data.objects_data.ids[editor_s.selected_entity] = new_idx;

			auto &new_mesh = model_handles[new_idx];
			void *mesh_p;
			ecs::get_component_chill(
				scene.entities.mesh_storage,
				ecs::entity{(uint32_t)editor_s.selected_entity},
				sizeof(core::mesh_comp), &mesh_p);
			// Doesn't make copy if you're luucky, because hopefully compiler
			// optimizes it into prvalue
			new (mesh_p) core::mesh_comp{core::create_mesh_comp(&new_mesh)};

			core::upload_scene_data(scene);
		}
		break;

		case (input::state_idx)editor::input_state::ScrollTexture:
		{
			const int32_t dir = action_data.value;
			if (dir == 0)
			{
				break;
			}

			if (editor_s.selected_entity == -1)
			{
				LOG("Can't scroll texture when no entity is selected");
				continue;
			}

			LOG("Comp dir: " << dir);
			// Yea this shits about to explode any minute, just like everything
			// else hahah, gl xd
			// auto &entity = m_selected_entity(state->E_editor_state);
			auto &scene = core::get_current_scene(state->scenes_state);
			// state->am_state->scenes
			am::scene_data_ &scene_data = am::get_scene(
				state->am_state, am::scene_handle_{scene.am_handle.value});

			GOODERT((editor_s.selected_entity <
			         (decltype(editor_state_::selected_entity))
			             scene_data.objects_data.texture_map.size()),
			        "You need to add new objects_data if you want to get it on "
			        "a new entity bud, texture");

			auto texture_idx =
				scene_data.objects_data.texture_map[editor_s.selected_entity];
			// Resetting this to -1 when switching to a new entity
			const uint32_t old_idx =
				(editor_s.current_texture_idx == -1)
					? texture_idx
					: (int32_t)editor_s.current_texture_idx;

			const auto new_tex_idx = (old_idx + dir);
			if (new_tex_idx < 0 ||
			    new_tex_idx >= state->am_state.texture_files.size())
			{
				LOG("Tried scrolling texture uob");
				break;
			}

			LOG("Old idx: " << texture_idx << " New idx: " << new_tex_idx);

			// Update curent mesh idx for next walk
			editor_s.current_texture_idx = new_tex_idx;

			// Write the new data. For consitency, since I'm writing mesh idx.
			scene_data.objects_data.texture_map[editor_s.selected_entity] =
				new_tex_idx;

			void *texture_p;
			ecs::get_component_chill(
				scene.entities.texture_storage,
				ecs::entity{(uint32_t)editor_s.selected_entity},
				sizeof(core::texture_comp), &texture_p);
			*((uint32_t *)texture_p) = new_tex_idx;
			LOG("Entity: " << editor_s.selected_entity
			               << " New texture idx: " << *((uint32_t *)texture_p));

			core::upload_scene_data(scene);
		}
		break;

		case (input::state_idx)editor::input_state::WriteScene:
		{
			core::write_scene(written_scene_path, state);
		}
		break;

		case (input::state_idx)editor::input_state::LoadWrittenScene:
		{
			core::set_scene(state, written_scene_path);
			select_entity(state, 0);
		}
		break;

		case (input::state_idx)editor::input_state::ReloadScene:
		{
			core::reload_current_scene(state);
			select_entity(state, 0);
		}
		break;

		case (input::state_idx)editor::input_state::SaveState:
		{
			LOG("SAVE STATE");
			core::save_state(state);
		}
		break;

		case (input::state_idx)editor::input_state::LoadState:
		{
			LOG("USE SAVED STATE");
			core::use_saved_state(state);
			// std::vector<ecs::entity_id_t> entities(
			// 	state->scenes_state.scenes.data[0]
			// 		.entities.transform_storage.bookkeeping.base /
			// 	sizeof(ecs::entity_id_t));
			// entities.front() = *reinterpret_cast<ecs::entity_id_t *>(
			// 	&state->scenes_state.scenes.data[0]
			// 		 .entities.transform_storage.bookkeeping.base);

			select_entity(state, 0);
		}
		break;

		default:
		{
			LOG("Implementation for admin input is missing for: "
			    << action_data.action);
		}
		break;
		}
	}
}

void editor::update_end(MinE::engine_state_ *state) noexcept
{
	if (!state->E_editor_state->is_playing)
	{
		editor::imgui_update_end();
	}
}

void editor::terminate() noexcept { editor::imgui_terminate(); }

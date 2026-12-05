#include "editor.h"
#include "../assetManager.h"
#include "../input/new_input.h"
#include "../macros.h"
#include "../minE.h"
#include "../util/ecs.h"
#include <glad/glad.h>

#include "bindInputs.h"
#include "eImGui.h"

#define es /*Get a ref to E_editor_state */                                    \
	(*static_cast<editor::editor_state_ *>(state->E_editor_state))

#define m_selected_entity(editor_state)                                        \
	(*reinterpret_cast<ecs::entity *>(                                         \
		(*static_cast<editor::editor_state_ *>(editor_state)).selected.mem))

void editor::init(MinE::engine_state_ *state) noexcept
{
	LOG("Begin init");
	editor::imgui_init(&state->window);

	LOG("Binding input");
	editor::bind_inputs(((editor_state_ *)state->E_editor_state)->inp_owner);

	// Record game mouse pos so we can set it back when toggling to game, so the
	// game doesn't get a delta from the mouse movement in the editor
	editor_state_::mouse_pos_ mp{};
	platform::get_cursor_pos(state->window, mp.x, mp.y);
	es.game_mouse_pos = mp;
	es.mouse_pos = mp;

	platform::set_cursor_mode(state->window, platform::cursor_mode::Normal);
}

void editor::update(MinE::engine_state_ *state) noexcept
{
	platform::get_cursor_pos(state->window, es.mouse_pos.x, es.mouse_pos.y);

	// Only update imgui if we aren't playing
	if (!es.is_playing)
	{
		editor::imgui_update_begin();
	}

	// Always pull input
	new_input::action_owner &editor_inp_owner =
		*((editor_state_ *)state->E_editor_state)->inp_owner;

	auto editor_dirt_inp_states =
		new_input::get_dirty_actions(editor_inp_owner);

	for (auto &action_data : editor_dirt_inp_states)
	{
		switch (action_data.action)
		{
		case (new_input::state_idx)editor::input_state::Quit:
		{
			LOG("Queueing close");
			platform::qclose(state->window);
		}
		break;

		case (new_input::state_idx)editor::input_state::ToggleLineMode:
		{
			LOG("ToggleLineMode");
			es.is_line_mode = !es.is_line_mode;
			glPolygonMode(GL_FRONT_AND_BACK,
			              es.is_line_mode ? GL_LINE : GL_FILL);
		}
		break;

		case (new_input::state_idx)editor::input_state::ToggleCursor:
		{
			LOG("Toggle editor/game");
			// If you were playing, record the mouse pos
			if (es.is_playing)
			{
				es.game_mouse_pos = es.mouse_pos;
			}

			es.is_playing = !es.is_playing;
			platform::set_cursor_mode(
				state->window, es.is_playing ? platform::cursor_mode::Hidden
											 : platform::cursor_mode::Normal);

			// We toggled to playing, use the recorded mouse pos
			if (es.is_playing)
			{
				platform::set_cursor_pos(state->window, es.game_mouse_pos.x,
				                         es.game_mouse_pos.y);
			}
		}
		break;

		case (new_input::state_idx)editor::input_state::ToggleScene:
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
		}
		break;

		case (new_input::state_idx)editor::input_state::FirstScene:
		{
			LOG("Using hardcoded file path for first scene");
			constexpr char second_scene_file[] = "asset/scene/start_up.sid";
			core::set_scene(state, second_scene_file);
		}
		break;

		case (new_input::state_idx)editor::input_state::SecondScene:
		{
			LOG("Using hardcoded file path for second scene");
			constexpr char second_scene_file[] = "asset/scene/scene2.sid";
			core::set_scene(state, second_scene_file);
		}
		break;

		case (new_input::state_idx)editor::input_state::AddEntity:
		{
			auto &current_scene = core::get_current_scene(state->scenes_state);
			const am::model_handle &model_handle =
				state->am_state->model_handles.handles[1];
			core::create_entity(current_scene.entities, &model_handle, 0);
			core::upload_scene_data(
				core::get_current_scene(state->scenes_state));
		}
		break;

		case (new_input::state_idx)editor::input_state::RemoveEntity:
		{
			auto &scene = core::get_current_scene(state->scenes_state);
			if (scene.entities.count == 0)
			{
				LOG("No entities left to remove");
				break;
			}

			core::hide_entity(scene.entities,
			                  &m_selected_entity(state->E_editor_state));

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

		case (new_input::state_idx)editor::input_state::ScrollEntity:
		{
			const int32_t dir = action_data.value;
			if (dir == 0)
			{
				break;
			}

			LOG("Dir: " << dir);
			auto &entity = m_selected_entity(state->E_editor_state);
			const int32_t new_id = (entity.id + dir);
			if (new_id < 0 ||
			    new_id >= (int32_t)core::get_current_scene(state->scenes_state)
			                  .entities.count)
			{
				LOG("Tried scrolling uob");
				break;
			}

			entity.id = new_id;
			LOG("New selected entity: " << entity.id);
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
	if (!es.is_playing)
	{
		editor::imgui_update_end();
	}
}

void editor::terminate() noexcept { editor::imgui_terminate(); }

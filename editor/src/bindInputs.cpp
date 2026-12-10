#include "bindInputs.h"
#include "input/input.h"

using namespace input;

void editor::bind_inputs(input::action_owner *editor_p) noexcept
{
	auto &editor = *editor_p;

	// --- Admin
	meta_key close{editor, (key_state_t)key_state::Pressed,
	               (state_idx)input_state::Quit, action_effect::Toggle,
	               key_state::Up};

	meta_key toggle_split_screen{editor, (key_state_t)key_state::Pressed,
	                             (state_idx)input_state::ToggleSplitScreen,
	                             action_effect::Toggle, key_state::Up};

	meta_key toggle_line_mode{editor, (key_state_t)key_state::Pressed,
	                          (state_idx)input_state::ToggleLineMode,
	                          action_effect::Toggle, key_state::Up};

	meta_key mighty_action{editor, (key_state_t)key_state::Pressed,
	                       (state_idx)input_state::MightyAction,
	                       action_effect::Toggle, key_state::Up};

	meta_key toggle_cursor{editor, (key_state_t)key_state::Pressed,
	                       (state_idx)input_state::ToggleEditorMode,
	                       action_effect::Toggle, key_state::Up};

	meta_key toggle_scene{editor, (key_state_t)key_state::Pressed,
	                      (state_idx)input_state::ToggleScene,
	                      action_effect::Toggle, key_state::Up};

	meta_key set_first_scene{editor, (key_state_t)key_state::Pressed,
	                         (state_idx)input_state::FirstScene,
	                         action_effect::Toggle, key_state::Up};

	meta_key set_second_scene{editor, (key_state_t)key_state::Pressed,
	                          (state_idx)input_state::SecondScene,
	                          action_effect::Toggle, key_state::Up};

	meta_key add_entity{editor, (key_state_t)key_state::Pressed,
	                    (state_idx)input_state::AddEntity,
	                    action_effect::Toggle, key_state::Up};

	meta_key remove_entity{editor, (key_state_t)key_state::Pressed,
	                       (state_idx)input_state::RemoveEntity,
	                       action_effect::Toggle, key_state::Up};

	// Scroll entity begin
	meta_key next_entity{editor, (key_state_t)key_state::PressedAndReleased,
	                     (state_idx)input_state::ScrollEntity,
	                     action_effect::Positive, key_state::Up};
	meta_key prev_entity{editor, (key_state_t)key_state::PressedAndReleased,
	                     (state_idx)input_state::ScrollEntity,
	                     action_effect::Negative, key_state::Up};
	// Scroll entity end

	// Scroll mesh begin
	meta_key next_mesh{editor, (key_state_t)key_state::PressedAndReleased,
	                   (state_idx)input_state::ScrollMesh,
	                   action_effect::Positive, key_state::Up};
	meta_key prev_mesh{editor, (key_state_t)key_state::PressedAndReleased,
	                   (state_idx)input_state::ScrollMesh,
	                   action_effect::Negative, key_state::Up};
	// Scroll mesh end
	// Scroll texture begin
	meta_key next_texture{editor, (key_state_t)key_state::PressedAndReleased,
	                      (state_idx)input_state::ScrollTexture,
	                      action_effect::Positive, key_state::Up};
	meta_key prev_texture{editor, (key_state_t)key_state::PressedAndReleased,
	                      (state_idx)input_state::ScrollTexture,
	                      action_effect::Negative, key_state::Up};
	// Scroll texture end
	//
	meta_key write_scene{editor, (key_state_t)key_state::Pressed,
	                     (state_idx)input_state::WriteScene,
	                     action_effect::Toggle, key_state::Up};

	meta_key load_written_scene{editor, (key_state_t)key_state::Pressed,
	                            (state_idx)input_state::LoadWrittenScene,
	                            action_effect::Toggle, key_state::Up};

	meta_key reload_scene{editor, (key_state_t)key_state::Pressed,
	                      (state_idx)input_state::ReloadScene,
	                      action_effect::Toggle, key_state::Up};

	// Engine
	meta_key save_state{editor, (key_state_t)key_state::Pressed,
	                    (state_idx)input_state::SaveState,
	                    action_effect::Toggle, key_state::Up};

	meta_key load_state{editor, (key_state_t)key_state::Pressed,
	                    (state_idx)input_state::LoadState,
	                    action_effect::Toggle, key_state::Up};

	// --- Admin
	bind(key::ESC, close);
	bind(key::Space, toggle_split_screen);
	bind(key::F, toggle_line_mode);
	bind(key::M, mighty_action);
	bind(key::T, toggle_cursor);
	bind(key::Tab, toggle_scene);
	// bind(key::One, set_first_scene);
	// bind(key::Two, set_second_scene);
	// bind(key::Enter, add_entity);
	bind(key::Back, remove_entity);
	bind(key::K, prev_entity);
	bind(key::J, next_entity);
	bind(key::H, prev_mesh);
	bind(key::L, next_mesh);
	bind(key::Left, prev_texture);
	bind(key::Right, next_texture);
	bind(key::V, write_scene);
	bind(key::Tilde, load_written_scene);
	bind(key::R, reload_scene);

	bind(key::E, save_state);
	bind(key::N, load_state);
	// --- Admin end
}

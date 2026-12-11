#pragma once

#include <cstdint>
namespace input
{
struct action_owner;
};

namespace editor
{
enum class input_state : uint8_t
{
	Quit = 31, // For now game has 0 to 30
	ToggleSplitScreen,
	ToggleLineMode,
	MightyAction,
	Change,
	ToggleScene,
	FirstScene,
	SecondScene,
	AddEntity,
	RemoveEntity,
	ScrollEntity,
	ScrollMesh,
	ScrollTexture,
	WriteScene,
	LoadWrittenScene,
	ReloadScene,
	SaveState,
	LoadState,
	ToggleEditorMode = 63,
	UOB = 64
};

void bind_inputs(input::action_owner *admin_p) noexcept;

} // namespace editor

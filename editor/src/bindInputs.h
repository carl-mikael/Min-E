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
	Quit = 15, // For now game has 0 to 20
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
	ToggleEditorMode = 31 // 31 Is the last slot
};

void bind_inputs(input::action_owner *admin_p) noexcept;

} // namespace editor

#pragma once

namespace MinE
{
struct engine_state_;
}

namespace platform
{
struct window_data;
}

namespace editor
{

void imgui_init(platform::window_data *window) noexcept;
void imgui_update_begin(MinE::engine_state_ *state) noexcept;
void imgui_update_end() noexcept;
void imgui_terminate() noexcept;

} // namespace editor

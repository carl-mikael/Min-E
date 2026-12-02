#pragma once

namespace platform
{
struct window_data;
}

namespace editor
{

void imgui_init(platform::window_data *window) noexcept;
void imgui_update_begin() noexcept;
void imgui_update_end() noexcept;
void imgui_terminate() noexcept;

} // namespace editor

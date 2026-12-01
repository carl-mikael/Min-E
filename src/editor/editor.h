#pragma once
#include "../platform/platform.h"

namespace editor
{

void init(platform::window_data window) noexcept;

void update_begin() noexcept;
void update_end() noexcept;
void terminate() noexcept;

} // namespace editor

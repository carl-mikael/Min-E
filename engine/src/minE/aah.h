#pragma once

#include "renderer/renderer.h"

namespace MinE
{
bool init_render_state(renderer::state_ &out_rend_state) noexcept;
void use_shader(renderer::shader_data_ &shader_data) noexcept;
void reload_dirty_shaders(renderer::shader_data_ &shader_data) noexcept;

} // namespace MinE

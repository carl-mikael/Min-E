#pragma once

#include "renderer/renderer.h"

namespace MinE
{
struct engine_state_;

bool init_render_state(renderer::state_ &out_rend_state) noexcept;
void use_shader(renderer::shader_data_ &shader_data) noexcept;

void reload_dirty_shaders(renderer::shader_data_ &shader_data) noexcept;
// void reload_dirty_objs(MinE::engine_state_ *state) noexcept;
void reload_dirty_textures(MinE::engine_state_ *state) noexcept;

} // namespace MinE

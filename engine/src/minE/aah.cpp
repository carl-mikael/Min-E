#include "aah.h"
#include "macros.h"
#include "renderer/renderer.h"
#include "util/util.h"

#include <filesystem>
#include <string>

namespace
{

bool read_glsl_semantics(std::string &out_semantics) noexcept
{
	const bool success =
		util::read_file("../engine/src/" GLSL_SEMANTICS_STR, out_semantics);
	return success;
}

bool try_compile_shader_program(
	renderer::shader_data_ &out_shader_data) noexcept
{
	std::string glsl_semantics_str{};
	read_glsl_semantics(glsl_semantics_str);

	m_get_last_write(out_shader_data.vertex_shader) =
		std::filesystem::last_write_time(out_shader_data.vertex_shader.path);
	m_get_last_write(out_shader_data.frag_shader) =
		std::filesystem::last_write_time(out_shader_data.frag_shader.path);

	out_shader_data.vertex_shader.is_dirty = false;
	out_shader_data.frag_shader.is_dirty = false;

	renderer::shader_program new_prog;
	if (!renderer::create_program(glsl_semantics_str.c_str(),
	                              out_shader_data.vertex_shader.path,
	                              out_shader_data.frag_shader.path, new_prog))
	{
		LOG("failed to recompile shader program");
		return false;
	}

	renderer::delete_shader(out_shader_data.program);
	out_shader_data.program = new_prog;
	out_shader_data.shader_prog_dirty = true;

	return true;
}

void check_shaders(renderer::shader_data_ &shader_data) noexcept
{
	auto lwt = std::filesystem::last_write_time(shader_data.vertex_shader.path);

	if (lwt > m_get_last_write(shader_data.vertex_shader))
	{
		LOG("Vertex file is old!");
		m_get_last_write(shader_data.vertex_shader) = lwt;
		shader_data.vertex_shader.is_dirty = true;
	}

	lwt = std::filesystem::last_write_time(shader_data.frag_shader.path);
	if (lwt > m_get_last_write(shader_data.frag_shader))
	{
		LOG("Fragment file is old!");
		m_get_last_write(shader_data.frag_shader) = lwt;
		shader_data.frag_shader.is_dirty = true;
	}
}
} // namespace

bool MinE::init_render_state(renderer::state_ &rend_state) noexcept
{
	LOG("INIT RENDER STASTTE");

	// Creating and allocating rendering stuff here
	// And binding vao, and setting cull face & depth test
	renderer::create_state(rend_state);

	constexpr char vertex_src_path[] = "../engine/shader/basic.vert";
	constexpr char fragment_src_path[] = "../engine/shader/basic.frag";
	std::memcpy(rend_state.shader_data.vertex_shader.path, vertex_src_path,
	            std::size(vertex_src_path));
	std::memcpy(rend_state.shader_data.frag_shader.path, fragment_src_path,
	            std::size(fragment_src_path));

	const bool success = try_compile_shader_program(rend_state.shader_data);
	if (!success)
	{
		LOG("FAILED trying to compile shader program in init faaaaaaace");
		return false;
	}

	use_shader(rend_state.shader_data);

	return true;
}

void MinE::use_shader(renderer::shader_data_ &shader_data) noexcept
{
	shader_data.shader_prog_dirty = false;
	renderer::use_shader(shader_data.program);
}

void MinE::reload_dirty_shaders(renderer::shader_data_ &shader_data) noexcept
{
	check_shaders(shader_data);

	if (shader_data.vertex_shader.is_dirty || shader_data.frag_shader.is_dirty)
	{
		try_compile_shader_program(shader_data);
	}

	if (shader_data.shader_prog_dirty)
	{
		shader_data.shader_prog_dirty = false;
		use_shader(shader_data);
	}
}

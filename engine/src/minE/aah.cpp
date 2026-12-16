#include "aah.h"
#include "assetManager.h"
#include "macros.h"
#include "minE.h"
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

void check_objs(MinE::engine_state_ *state) noexcept
{
	for (auto &model : state->am_state.model_files)
	{
		auto lwt = std::filesystem::last_write_time(model.name);
		if (lwt > m_get_last_write(model))
		{
			LOG("Dirty model: " << model.name);
			m_get_last_write(model) = lwt;
			model.is_dirty = true;
		}
	}
}

// void reload_objects(MinE::engine_state_ *state) noexcept
// {
// 	LOG("RELOADING objects!");
// 	am::mesh_data_ models_data{};
// 	am::reload_models(state->am_state, models_data);
// 	core::upload_models(state, &models_data);
// }

void check_textures(am::am_state_ *am_state) noexcept
{
	for (auto &tex_file : am_state->texture_files)
	{
		auto lwt = std::filesystem::last_write_time(tex_file.name);
		if (lwt > m_get_last_write(tex_file))
		{
			LOG("Dirty tex_file: " << tex_file.name);
			m_get_last_write(tex_file) = lwt;
			tex_file.is_dirty = true;
		}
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

// // I'm storing all vertices, and all indices, in contiguouse buffers. One for
// // vertices and one for indices..
// // So to make a simple draft of hotreloading models, I'll reload all of them
// // when any of them are dirty.
// void MinE::reload_dirty_objs(MinE::engine_state_ *state) noexcept
// {
// 	check_objs(state);

// 	bool any_model_is_dirty = false;
// 	for (auto &model : state->am_state.model_files)
// 	{
// 		if (model.is_dirty)
// 		{
// 			any_model_is_dirty = true;
// 			break;
// 		}
// 	}

// 	if (!any_model_is_dirty)
// 	{
// 		return;
// 	}

// 	reload_objects(state);
// }

void MinE::reload_dirty_textures(MinE::engine_state_ *state) noexcept
{
	check_textures(&state->am_state);

	for (uint32_t i{0}; i < state->am_state.texture_files.size(); ++i)
	{
		auto &tex_file = state->am_state.texture_files[i];
		if (tex_file.is_dirty)
		{
			const unsigned char *tex_data;
			am::load_texture(tex_file.name, &tex_data);
			if (tex_data == nullptr)
			{
				// This happens almost every time (somtimes it works first try).
				// But, it has always managed to load it the next frame. Not
				// sure as to why, but my guess is that it's an os file access
				// thing.
				continue;
			}

			renderer::upload_texture(state->rend_state.tex_storage, i,
			                         tex_data);

			am::free_texture(tex_data);
			tex_file.is_dirty = false;
		}
	}
}

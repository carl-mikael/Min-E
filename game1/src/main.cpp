#pragma once
#include "assetManager.h"
#include "core/sceneFace.h"
#include "input/gInput.h"
#include "macros.h"
#include "minE.h"
#include "platform/platform.h"
#include "renderer/renderer.h"
#include "util/ecs.h"
#include "util/util.h"

#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/fwd.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "glm/trigonometric.hpp"
#include <cassert>
#include <filesystem>
#include <glm/glm.hpp>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>

#define m_gs(state) /*Get a ref to game_state */                               \
	(*static_cast<game1::game_state *>(state->user_state))

namespace temp
{
struct file_
{
	const char *const path;
	std::filesystem::file_time_type last_write;
	bool is_dirty;
};
} // namespace temp

namespace temp_shaders
{
constexpr const char vertex_src_path[] = "../engine/shader/basic.vert";
constexpr const char fragment_src_path[] = "../engine/shader/basic.frag";

temp::file_ vertex_shader{vertex_src_path, {}, false};
temp::file_ frag_shader{fragment_src_path, {}, false};

renderer::shader_program program;
bool shader_prog_dirt;

void try_compile_shader_program() noexcept
{
	std::string glsl_semantics{};
	util::read_file("../engine/src/" GLSL_SEMANTICS_STR, glsl_semantics);
	renderer::shader_program new_prog;

	vertex_shader.last_write =
		std::filesystem::last_write_time(temp_shaders::vertex_src_path);
	frag_shader.last_write =
		std::filesystem::last_write_time(temp_shaders::fragment_src_path);

	vertex_shader.is_dirty = false;
	frag_shader.is_dirty = false;

	if (!renderer::create_program(glsl_semantics, temp_shaders::vertex_src_path,
	                              temp_shaders::fragment_src_path, new_prog))
	{
		LOG("failed to recompile shader program");
		return;
	}

	renderer::delete_shader(temp_shaders::program);
	temp_shaders::program = new_prog;
	shader_prog_dirt = true;
}

void use_shader_program() noexcept
{
	shader_prog_dirt = false;
	renderer::use_shader(temp_shaders::program);
}

void check_shaders() noexcept
{
	auto lwt = std::filesystem::last_write_time(temp_shaders::vertex_src_path);
	if (lwt > vertex_shader.last_write)
	{
		LOG("Vertex file is old!");
		vertex_shader.last_write = lwt;
		vertex_shader.is_dirty = true;
	}

	lwt = std::filesystem::last_write_time(temp_shaders::fragment_src_path);
	if (lwt > frag_shader.last_write)
	{
		LOG("Fragment file is old!");
		frag_shader.last_write = lwt;
		frag_shader.is_dirty = true;
	}
}

void logic() noexcept
{
	temp_shaders::check_shaders();
	if (temp_shaders::vertex_shader.is_dirty ||
	    temp_shaders::frag_shader.is_dirty)
	{
		temp_shaders::try_compile_shader_program();
	}

	if (temp_shaders::shader_prog_dirt)
	{
		temp_shaders::shader_prog_dirt = false;
		temp_shaders::use_shader_program();
	}
}

} // namespace temp_shaders

namespace temp_obj
{
const char *models[]{
	"asset/model/cube.obj",
	"asset/model/tree.obj",
	"asset/model/StoneGolem.obj",
};

temp::file_ obj_files[]{
	temp::file_{models[0], {}, false},
	temp::file_{models[1], {}, false},
	temp::file_{models[2], {}, false},
};

void check_objs() noexcept
{
	for (auto &model : obj_files)
	{
		auto lwt = std::filesystem::last_write_time(model.path);
		if (lwt > model.last_write)
		{
			LOG("Dirty model: " << model.path);
			model.last_write = lwt;
			model.is_dirty = true;
		}
	}
}

void upload_loaded_models(renderer::state_ &rend_state,
                          const am::models_data &models_data) noexcept
{
	for (auto &model : obj_files)
	{
		model.is_dirty = false;
	}

	renderer::float_view vertices{
		.data =
			(decltype(renderer::float_view::data))models_data.vertices.data(),
		.bytes = models_data.bytes.vertices_size};
	renderer::uint_view_ indices{
		.data =
			(decltype(renderer::uint_view_::data))models_data.indices.data(),
		.bytes = models_data.bytes.indices_size};

	constexpr const uint32_t offsets = 0;
	renderer::upload_models(rend_state, offsets, vertices, offsets, indices);
}

void load_objects(MinE::engine_state_ *state) noexcept
{
	LOG("Loading objects!");
	am::models_data models_data{};
	if (!am::load_models(models, std::size(models), models_data,
	                     *state->am_state))
	{
		LOG("I DON'T THINK THIS SHOULD HAPPEN");
	}

	temp_obj::upload_loaded_models(state->rend_state, models_data);
}

void reload_objects(MinE::engine_state_ *state) noexcept
{
	LOG("RELOADING objects!");
	am::models_data models_data{};
	am::reload_models(*state->am_state, models_data);

	temp_obj::upload_loaded_models(state->rend_state, models_data);
}

// I'm storing all vertices, and all indices, in contiguouse buffers. One for
// vertices and one for indices..
// So to make a simple draft of hotreloading models, I'll reload all of them
// when any of them are dirty.
void reload_objs_if_dirty(MinE::engine_state_ *state) noexcept
{
	bool any_model_is_dirty = false;
	for (auto &model : obj_files)
	{
		if (model.is_dirty)
		{
			any_model_is_dirty = true;
			break;
		}
	}

	if (!any_model_is_dirty)
	{
		return;
	}

	temp_obj::reload_objects(state);
}

void logic(MinE::engine_state_ *state) noexcept
{
	check_objs();
	reload_objs_if_dirty(state);
}

} // namespace temp_obj

namespace temp_tex
{
const char *textures[]{
	"asset/model/plank.jpg",
	"asset/model/bamboo.jpg",
	"asset/model/panel.jpg",
};

temp::file_ texture_files[]{
	{textures[0], {}, false},
	{textures[1], {}, false},
	{textures[2], {}, false},
};

void load_textures(MinE::engine_state_ *state) noexcept
{
	const unsigned char *textures_data[std::size(textures)];
	am::load_textures(*state->am_state, textures, std::size(textures),
	                  textures_data);

	for (auto &tex_file : texture_files)
	{
		tex_file.is_dirty = false;
	}

	renderer::upload_textures(state->rend_state.tex_storage, 0, textures_data,
	                          std::size(textures_data));
	am::free_textures(textures_data, std::size(textures_data));
}

void reload_dirty_textures(MinE::engine_state_ *state) noexcept
{
	for (uint32_t i{0}; i < std::size(textures); ++i)
	{
		auto &tex_file = texture_files[i];
		if (tex_file.is_dirty)
		{
			const unsigned char *tex_data;
			am::load_texture(textures[i], &tex_data);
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

void check_textures() noexcept
{
	for (auto &tex_file : texture_files)
	{
		auto lwt = std::filesystem::last_write_time(tex_file.path);
		if (lwt > tex_file.last_write)
		{
			LOG("Dirty tex_file: " << tex_file.path);
			tex_file.last_write = lwt;
			tex_file.is_dirty = true;
		}
	}
}

void logic(MinE::engine_state_ *state) noexcept
{
	temp_tex::check_textures();
	temp_tex::reload_dirty_textures(state);
}

} // namespace temp_tex

namespace game1
{

using vec2d = glm::vec<2, double>;
using vec2i = glm::vec<2, int32_t>;

struct player_
{
	input::action_owner inp_handle;
	glm::mat4 transform;
	vec2i movement_inp;
	float movement_speed{20};
	float yaw_speed{1};
};

struct game_state
{
	player_ player1;
	renderer::camera_ camera;
};

} // namespace game1

void preloop(MinE::engine_state_ *state)
{
	game1::game_state &game_state = m_gs(state);

#pragma region new_shit
	temp_obj::load_objects(state);
	temp_tex::load_textures(state);

	core::scene_input_ scene_input{"asset/scene/written.sid", 100, 0};

	core::scene_handle_ scene_handle{};
	core::add_scene(state, scene_input, scene_handle);
	// Set scene to first scene
	core::set_scene(state, scene_handle);

	game_state.player1 = game1::player_{input::get_new_owner(), glm::mat4{1},
	                                    glm::vec2{0}, 20.0f, 1.0f};

	const auto &scene = core::get_current_scene(state->scenes_state);
	const auto &am_scene =
		am::get_scene(*state->am_state, {scene.am_handle.value});
	glm::vec3 player1_translation{};
	std::memcpy(glm::value_ptr(player1_translation), am_scene.start_pos,
	            sizeof(am_scene.start_pos));
	game_state.player1.transform =
		glm::translate(game_state.player1.transform, player1_translation);

	constexpr float near{0.1f}, far{100.0f};
	constexpr float fov{glm::radians(45.0f)};

	glm::mat4 perspective = glm::perspective(
		fov, platform::get_aspect(state->window, false), near, far);
	game_state.camera = renderer::create_matrix_ubo();

	renderer::upload_projection(game_state.camera, glm::value_ptr(perspective));

	glm::mat4 view = glm::lookAt(glm::vec3{0, 5, 30}, glm::vec3{0, 5, 0},
	                             glm::vec3{0, 1, 0});

	renderer::upload_view(game_state.camera, glm::value_ptr(view));
#pragma endregion

	platform::set_cursor_mode(state->window, platform::cursor_mode::Hidden);

	game_state.player1.inp_handle = input::get_new_owner();
	game1::bind_inputs(game_state.player1.inp_handle);

	platform::set_cursor_pos(state->window, (double)state->window.width / 2,
	                         (double)state->window.height / 2);

	temp_shaders::try_compile_shader_program();
	temp_shaders::use_shader_program();
}

void update(MinE::engine_state_ *state)
{
	game1::game_state &game_state = m_gs(state);

	auto p1_dirty_inp_states =
		input::get_dirty_actions(game_state.player1.inp_handle);
	for (auto &action_data : p1_dirty_inp_states)
	{
		switch (action_data.action)
		{
		case (input::state_idx)game1::input_state::YAxis:
		{
			game_state.player1.movement_inp.y = action_data.value;
		}
		break;

		case (input::state_idx)game1::input_state::XAxis:
		{
			game_state.player1.movement_inp.x = action_data.value;
		}
		break;

		default:
		{
			LOG("Implementation for player input is missing for: "
			    << action_data.action);
		}
		break;
		}
	}
#pragma endregion

	temp_obj::logic(state);
	temp_tex::logic(state);
	temp_shaders::logic();

#pragma region handle-input
	game1::vec2d mouse_delta{};
	platform::get_mouse_delta(mouse_delta.x, mouse_delta.y);
	if (mouse_delta != game1::vec2d(0))
	{
		const game1::vec2d rotation = mouse_delta *
		                              (double)game_state.player1.yaw_speed *
		                              platform::delta_time(state->timer) * -1.;

		game_state.player1.transform *=
			glm::rotate(glm::mat4{1}, (float)rotation.y, glm::vec3{1, 0, 0});

		glm::vec3 player1_up =
			glm::inverse(game_state.player1.transform) * glm::vec4(0, 1, 0, 0);
		game_state.player1.transform *=
			glm::rotate(glm::mat4{1}, (float)rotation.x, player1_up);
	}

	if (game_state.player1.movement_inp != glm::vec<2, int32_t>{0})
	{
		glm::vec2 normalized_inp{glm::normalize(
			glm::vec<2, float>(game_state.player1.movement_inp))};

		glm::vec3 movement = glm::vec3{normalized_inp.x, 0, normalized_inp.y};

		movement *= static_cast<float>(game_state.player1.movement_speed *
		                               platform::delta_time(state->timer));
		game_state.player1.transform =
			glm::translate(game_state.player1.transform, movement);
	}
#pragma endregion

#pragma region logic
	// Static counter just for now
	static constinit double counter{0};
	++counter;

	auto &scene = core::get_current_scene(state->scenes_state);

	auto comp_it{
		ecs::comp_begin<glm::mat4>(m_transform_storage(scene.entities))};

	const auto end_comp_it{
		ecs::comp_end<glm::mat4>(m_transform_storage(scene.entities))};

	for (; comp_it != end_comp_it; ++comp_it)
	{
		const float move = 0.02f * sin(static_cast<float>(counter) * 0.025f);
		glm::vec3 comp_move =
			glm::inverse(comp_it.get()) * glm::vec4{0, move, 0, 0};
		comp_it.get() = glm::translate(comp_it.get(), comp_move);
	}

#pragma region logic
}

void render(MinE::engine_state_ *state)
{
	game1::game_state &game_state = m_gs(state);

	auto &scene = core::get_current_scene(state->scenes_state);

	glm::mat4 view = glm::inverse(game_state.player1.transform);
	renderer::upload_view(game_state.camera, glm::value_ptr(view));

	renderer::float_view model_view{
		.data = reinterpret_cast<float *>(
			m_transform_storage(scene.entities).components.buffer),
		.bytes = m_transform_storage(scene.entities).components.base,
	};
	renderer::set_model_matrices(model_view, scene.rend_data.model_matrices);

	renderer::command_view_ commands_view{
		reinterpret_cast<renderer::draw_command *>(
			m_mesh_storage(scene.entities).components.buffer),
		m_mesh_storage(scene.entities).components.base};
	renderer::set_draw_commands(commands_view, scene.rend_data.commands);

	renderer::set_texture_map_data(
		scene.rend_data.tex_map,
		m_texture_storage(scene.entities).components.base,
		reinterpret_cast<uint32_t *>(
			m_texture_storage(scene.entities).components.buffer));

	// Moved clear color and clear in here
	renderer::draw_scene(
		state->scenes_state.scenes.data[state->scenes_state.current.index]
			.rend_data);
}

void destroy(MinE::engine_state_ *) {}

int main(int, char **)
{
	MinE::game_callbacks_ game_functions{};
	game_functions.preloop_func = &preloop;
	game_functions.update_func = &update;
	game_functions.render_func = &render;
	game_functions.destroy_func = &destroy;

	game1::game_state game_state{};
	MinE::go(&game_functions, (void *)&game_state);
}

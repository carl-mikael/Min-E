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
constexpr const char vertex_src_path[] = "../engine/shader/basic.vert";
constexpr const char fragment_src_path[] = "../engine/shader/basic.frag";

std::filesystem::file_time_type vertex_file_time;
std::filesystem::file_time_type frag_file_time;

bool vert_shader_dirty;
bool frag_shader_dirty;

renderer::shader_program program;

bool shader_prog_dirt;

void recompile() noexcept
{
	std::string glsl_semantics{};
	util::read_file("../engine/src/" GLSL_SEMANTICS_STR, glsl_semantics);
	renderer::shader_program new_prog;

	temp::vertex_file_time =
		std::filesystem::last_write_time(temp::vertex_src_path);
	temp::frag_file_time =
		std::filesystem::last_write_time(temp::fragment_src_path);

	vert_shader_dirty = false;
	frag_shader_dirty = false;

	if (!renderer::create_program(glsl_semantics, temp::vertex_src_path,
	                              temp::fragment_src_path, new_prog))
	{
		LOG("failed to recompile shader program");
		return;
	}

	temp::program = new_prog;
	shader_prog_dirt = true;
}

void check(const char *path) noexcept
{
	auto lwt = std::filesystem::last_write_time(path);
	if (path == temp::vertex_src_path)
	{
		if (lwt > vertex_file_time)
		{
			LOG("Vertex file is old!");
			vertex_file_time = lwt;
			vert_shader_dirty = true;
		}
	}

	if (path == temp::fragment_src_path)
	{
		if (lwt > frag_file_time)
		{
			LOG("Fragment file is old!");
			frag_file_time = lwt;
			frag_shader_dirty = true;
		}
	}
}

} // namespace temp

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

void create_shader(renderer::shader_program &out_shader) noexcept
{
	std::string glsl_semantics{};
	util::read_file("../engine/src/" GLSL_SEMANTICS_STR, glsl_semantics);

	temp::vertex_file_time =
		std::filesystem::last_write_time(temp::vertex_src_path);
	temp::frag_file_time =
		std::filesystem::last_write_time(temp::fragment_src_path);

	const char *vertex_shader_path{temp::vertex_src_path};
	const char *fragment_shader_path{temp::fragment_src_path};
	CHECK(renderer::create_program(glsl_semantics, vertex_shader_path,
	                               fragment_shader_path, out_shader),
	      "Failed to create shader program");

	temp::program = out_shader;
}

} // namespace game1

void preloop(MinE::engine_state_ *state)
{
	game1::game_state &game_state = m_gs(state);

#pragma region new_shit
	const char *models[]{
		"asset/model/cube.obj",
		"asset/model/tree.obj",
		"asset/model/StoneGolem.obj",
	};

	am::models_data mesh_data{};
	am::load_models(models, std::size(models), mesh_data, *state->am_state);

	renderer::float_view vertices{
		.data = (decltype(renderer::float_view::data))mesh_data.vertices.data(),
		.bytes = mesh_data.bytes.vertices_size};
	renderer::uint_view_ indices{
		.data = (decltype(renderer::uint_view_::data))mesh_data.indices.data(),
		.bytes = mesh_data.bytes.indices_size};

	constexpr const uint32_t offsets = 0;
	renderer::upload_models(state->rend_state, offsets, vertices, offsets,
	                        indices);

	const char *textures[]{
		"asset/model/plank.jpg",
		"asset/model/bamboo.jpg",
		"asset/model/panel.jpg",
	};

	const unsigned char *textures_data[std::size(textures)];
	am::load_textures(*state->am_state, textures, std::size(textures),
	                  textures_data);

	renderer::upload_textures(state->rend_state.tex_storage, 0, textures_data,
	                          std::size(textures_data));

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

	renderer::shader_program shader{};
	game1::create_shader(shader);
	renderer::use_shader(shader);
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

	temp::check(temp::vertex_src_path);
	temp::check(temp::fragment_src_path);
	if (temp::vert_shader_dirty || temp::frag_shader_dirty)
	{
		temp::recompile();
	}

	if (temp::shader_prog_dirt)
	{
		temp::shader_prog_dirt = false;
		renderer::use_shader(temp::program);
	}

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

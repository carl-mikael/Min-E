#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace renderer
{
enum class e_texture_format : uint8_t
{
	INVALID,
	RGBA8,
};

struct slot_
{
	uint16_t used;
};

struct shader_program
{
	uint32_t program;
};

struct camera_ubo
{
	uint32_t handle;
};

struct texture_map_
{
	uint32_t handle;
	uint32_t capacity;
	uint32_t size;
};

struct texture2D
{
	uint32_t handle;
};

struct texture3D_
{
	uint32_t handle;
	int width;
	int height;
	e_texture_format format;
	uint32_t capacity;
	uint32_t size;
};

struct float_view
{
	const float *data;
	const size_t bytes;
};

struct uint_view_
{
	const uint32_t *data;
	const size_t bytes;
};

// Only used for renderer_state's vao right now.
struct handle_
{
	uint32_t id;
};

struct draw_command
{
	uint32_t index_count;
	uint32_t instance_count;
	uint32_t first_index;
	uint32_t base_vertex;
	uint32_t base_instance;
};

struct command_view_
{
	const draw_command *data;
	const size_t bytes;
};

struct commands_
{
	uint32_t handle;
	uint32_t capacity;
	uint32_t size;
};

struct model_matrices_
{
	uint32_t handle;
	uint32_t capacity;
	uint32_t size;
};

struct indices_
{
	uint32_t handle;
	uint32_t capacity;
	uint32_t size;
};

struct instance_offsets_
{
	uint32_t handle;
	uint32_t capacity;
	uint32_t size;
};

// data that vertex shader will use. As of now one slot would hold pos/normal/uv
// and another instance offsets
struct vertex_attr_data_
{
	slot_ slot;
	uint32_t handle; // (storage)
	uint32_t capacity;
	uint32_t size;
};

// Engine has an array of these, and a current one (an index into the array)
struct scene_
{
	texture_map_ tex_map;
	model_matrices_ model_matrices;
	instance_offsets_ instance_offsets;
	commands_ commands;
};

// Engine has like one of these
struct state_
{
	handle_ handle; // Vao
	slot_ slots;    // render state's slot state, which one's taken
	vertex_attr_data_ base_attributes; // pos/normal/uv
	vertex_attr_data_
		instance_offsets_attribute; // instance offsets attr, vec3 offsets
	indices_ indices;
	texture3D_ tex_storage; // all uploaded textures
};

// Every cap is in bytes
struct scene_input_
{
	uint32_t model_matrices_cap;
	uint32_t commands_cap;
	uint32_t texture_cap;
	uint32_t instance_offsets_cap;
};

struct scene_data_
{
	uint_view_ tex;
	float_view model_matrices;
	command_view_ commands;
	float_view instance_offsets;
};

bool create_program(const std::string_view &glsl_semantics,
                    const char *vertex_shader_path,
                    const char *fragment_shader_path,
                    shader_program &out_program) noexcept;

// m44 should be 64 bytes
void upload_projection(camera_ubo mubo, const float *m44) noexcept;

// m44 should be 64 bytes
void upload_view(camera_ubo mubo, const float *m44) noexcept;

[[nodiscard]]
camera_ubo create_matrix_ubo() noexcept;

void create_texture_map(const uint32_t layers,
                        texture_map_ &out_tex_map) noexcept;

void use_texture_map(const texture_map_ &in_tex_map) noexcept;

// void upload_texture_map_data(const texture_map_ tex_map_ubo,
//                              const size_t offset, const size_t bytes,
//                              const uint32_t *data) noexcept;

void upload_texture_map_data(texture_map_ &tex_map, const size_t offset,
                             const size_t bytes, const uint32_t *data) noexcept;

bool create_texture2D(const char *texture_path,
                      texture2D &out_texture_info) noexcept;

void bind_texture2D(const texture2D &texture_info) noexcept;

void create_texture3D(const int width, const int height,
                      const e_texture_format format, const uint32_t layers,
                      texture3D_ &out_tex3d) noexcept;

bool upload_texture(const texture3D_ tex3d, const uint32_t index,
                    const unsigned char *tex_data) noexcept;

bool upload_textures(const texture3D_ tex3d, const uint32_t offset,
                     const unsigned char **tex_data_arr,
                     const uint32_t count) noexcept;

void bind_texture3D(const texture3D_ tex3d) noexcept;

// bool upload_objects(const float_view &vertices, const uint_view &indices,
//                     slot_ &slots, handle_ &out_handle) noexcept;

// void upload_draw_commands(const command_view_ &commands,
//                           commands_ &out_commands) noexcept;

void upload_draw_commands(const uint32_t offset, const command_view_ &commands,
                          commands_ &out_commands) noexcept;

bool update_draw_commands(const command_view_ &commands,
                          const size_t bytes_offset,
                          const renderer::commands_ &commands_handle) noexcept;

void use_draw_commands(const commands_ &handle_) noexcept;

void create_model_matrices(const uint32_t capacity,
                           model_matrices_ &out_handle) noexcept;

void create_draw_commands(const uint32_t capacity,
                          commands_ &out_commands) noexcept;

bool upload_instance_offsets(const uint32_t offset, const float_view &offsets,
                             instance_offsets_ &out_handle) noexcept;

bool create_instance_offsets(const uint32_t capacity,
                             instance_offsets_ &out_handle) noexcept;

// bool upload_model_matrices(const float_view &models,
//                            model_matrices_ &out_models_handle) noexcept;

void upload_model_matrices(const uint32_t offset, const float_view &models,
                           model_matrices_ &handle) noexcept;

void use_matrices(const model_matrices_ &models_handle) noexcept;

bool add_instance_offset_attr(const handle_ &handle_, slot_ &slots_used,
                              slot_ &out_instance_offsets_slot) noexcept;

bool upload_instance_offsets(const float_view &offsets,
                             instance_offsets_ &out_handle) noexcept;

// void use_instance_offsets(const handle_ &handle_,
//                           const slot_ &instance_offset_slot,
//                           const instance_offsets_ &instance_offsets_)
//                           noexcept;

void use_instance_offsets(
	const state_ &state,
	const instance_offsets_ &instance_offsets_handle) noexcept;

bool update_matrices(const model_matrices_ &models_handle,
                     const size_t byte_offset,
                     const float_view &new_data) noexcept;

bool upload_instance_offsets(const float_view &offsets,
                             instance_offsets_ &out_handle) noexcept;

// For now this also "sets"/"creates" the rend_state. I.e. it sets the vao, vbo,
// ebo, slots...
void upload_models(state_ &state, const uint32_t vertices_offset,
                   const float_view &vertices, const uint32_t indices_offset,
                   const uint_view_ &indices) noexcept;

void draw_scene(const scene_ &scene) noexcept;

void create_state(state_ &out_state) noexcept;

void create_scene(const scene_input_ &scene_input, scene_ &out_scene) noexcept;

void upload_scene(const scene_data_ &scene_data, scene_ &scene) noexcept;

} // namespace renderer

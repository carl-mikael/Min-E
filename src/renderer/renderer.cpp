#include "renderer.h"
#include "../glslSemantics.h"
#include "../macros.h"
#include "../util/math.h"
#include "../util/util.h"
#include <bit>
#include <cstddef>
#include <cstdint>
#include <glad/glad.h>
#include <glm/mat4x4.hpp>
#include <stb_image.h>
#include <string>

#ifdef DEBUG
#include <iostream>
#endif

#define M44Size 64

namespace
{
bool could_compile(unsigned int shader, const char *shader_path) noexcept
{
	int success;
	char info_log[LOG_SIZE];
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		glGetShaderInfoLog(shader, sizeof(info_log), nullptr, info_log);
		LOG("Failed to compile shader: " << shader_path
		                                 << " info_log: " << info_log);

		return false;
	}

	return true;
}

bool set_unused_slot(renderer::slot_ &slots, renderer::slot_ &out_slot) noexcept
{
	uint16_t slots_left = static_cast<uint16_t>(std::countl_zero(slots.used));
	if (slots_left == 0)
	{
		LOG("No free slot, setting out_slot to 0");
		out_slot.used = 0;
		return false;
	}

	out_slot.used = 16 - slots_left;
	// LOG("Using slot: " << out_slot.used);
	uint16_t mask = uint16_t{1} << out_slot.used;

	slots.used |= mask;
	return true;
}

bool create_shader(unsigned int *out_shader, const char *shader_path,
                   const unsigned long type,
                   const std::string_view &glsl_semantics) noexcept
{
	if (!out_shader)
	{
		LOG("out_shader is nullptr, returning");
		return false;
	}

	*out_shader = glCreateShader(type);
	unsigned int shader = *out_shader;

	std::string shader_str{};
	if (!util::read_file(shader_path, shader_str))
	{
		return false;
	}

	std::string semantics_str{glsl_semantics};
	shader_str = GLSL_HEADER(semantics_str) + shader_str;

	const char *shader_src = shader_str.c_str();

	glShaderSource(shader, 1, &shader_src, nullptr);
	glCompileShader(shader);
	if (!could_compile(shader, shader_path))
	{
		return false;
	}

	return true;
}

void set_texture_params(
	decltype(renderer::texture2D::handle) tex_handle) noexcept
{
	glTextureParameteri(tex_handle, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTextureParameteri(tex_handle, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTextureParameteri(tex_handle, GL_TEXTURE_MIN_FILTER,
	                    GL_LINEAR_MIPMAP_LINEAR);
	glTextureParameteri(tex_handle, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

constexpr bool get_e_texture_format(const int nr_channels,
                                    GLenum &out_format) noexcept
{

	switch (nr_channels)
	{
	case 1:
		out_format = GL_RED;
		break;
	case 3:
		out_format = GL_RGB;
		break;
	case 4:
		out_format = GL_RGBA;
		break;
	default:
		out_format = GL_RED;
		GOODERT(false, "You don't handle format with this many channels: "
		                   << nr_channels);
		return false;
		break;
	}

	return true;
}

constexpr GLenum get_gl_format(const renderer::e_texture_format format) noexcept
{
	GLenum gl_format{GL_RGBA8};
	switch (format)
	{
	case (renderer::e_texture_format)0: // Incase I want to switch name.
	                                    // Invalid/None/etc.
	{
		LOG("Invalid format, using RGBA8");
	}
	break;
	case renderer::e_texture_format::RGBA8:
	{
		gl_format = GL_RGBA8;
	}
	break;
	default:
	{
		LOG("Unimplemented format, using RGBA8");
	}
	break;
	}

	return gl_format;
}

} // namespace

bool renderer::create_program(const std::string_view &glsl_semantics,
                              const char *vertex_shader_path,
                              const char *fragment_shader_path,
                              shader_program &out_program) noexcept
{
	GLuint vertex_shader, fragment_shader;

	if (!create_shader(&vertex_shader, vertex_shader_path, GL_VERTEX_SHADER,
	                   glsl_semantics) ||
	    !create_shader(&fragment_shader, fragment_shader_path,
	                   GL_FRAGMENT_SHADER, glsl_semantics))
	{
		return false;
	}

	GLuint program = glCreateProgram();
	glAttachShader(program, vertex_shader);
	glAttachShader(program, fragment_shader);

	glLinkProgram(program);

	int success;
	char info_log[LOG_SIZE];
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	if (!success)
	{
		glGetProgramInfoLog(program, sizeof(info_log), nullptr, info_log);
		LOG("Failed to compile shader program: " << info_log);
		return false;
	}

	glDetachShader(program, vertex_shader);
	glDetachShader(program, fragment_shader);

	glDeleteShader(vertex_shader);
	glDeleteShader(fragment_shader);

	out_program.program = program;
	return true;
}

void renderer::upload_projection(camera_ubo mubo, const float *m44) noexcept
{
	glNamedBufferSubData(mubo.handle, 0, M44Size, m44);
}

void renderer::upload_view(camera_ubo mubo, const float *m44) noexcept
{
	glNamedBufferSubData(mubo.handle, M44Size, M44Size, m44);
}

renderer::camera_ubo renderer::create_matrix_ubo() noexcept
{
	GLuint ubo;
	glCreateBuffers(1, &ubo);
	camera_ubo mubo{.handle = ubo};
	glNamedBufferStorage(ubo, 2 * M44Size, nullptr, GL_DYNAMIC_STORAGE_BIT);

	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_MATRICES, ubo);
	return mubo;
}

void renderer::create_texture_map(const uint32_t layers,
                                  texture_map_ &out_tex_map) noexcept
{
	glCreateBuffers(1, &out_tex_map.handle);
	// Each element in an array in ubo that uses std140 is 16 bytes
	glNamedBufferStorage(out_tex_map.handle, 16 * layers, nullptr,
	                     GL_DYNAMIC_STORAGE_BIT);

	out_tex_map.size = 0;
	out_tex_map.capacity = layers;
}

void renderer::use_texture_map(const texture_map_ &in_tex_map) noexcept
{
	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_TEXTURE_MAP, in_tex_map.handle);
}

void renderer::upload_texture_map_data(texture_map_ &tex_map,
                                       const size_t offset, const size_t bytes,
                                       const uint32_t *data) noexcept
{
	GOODERT((offset + bytes <= tex_map.capacity),
	        "Trying to write over capacity");
	// GOODERT((offset >= tex_map.size),
	//         "Overwriting old data, remove this if intentional");
	GOODERT((bytes > 0), "Uploading 0 bytes, don't do this");

	glNamedBufferSubData(tex_map.handle, offset, bytes, data);

	tex_map.size = MinEMath::max((offset + bytes), tex_map.size);
}

bool renderer::create_texture2D(const char *texture_path,
                                texture2D &out_texture_info) noexcept
{
	int width, height, nr_channels;
	unsigned char *tex_data =
		stbi_load(texture_path, &width, &height, &nr_channels, 0);

	if (tex_data == nullptr)
	{
		LOG("Couldn't load texture at: " << texture_path);
		return false;
	}

	glCreateTextures(GL_TEXTURE_2D, 1, &out_texture_info.handle);
	set_texture_params(out_texture_info.handle);

	GLenum format;
	get_e_texture_format(nr_channels, format);

	glTextureStorage2D(out_texture_info.handle, 1, format, width, height);
	glTextureSubImage2D(out_texture_info.handle, 0, 0, 0, width, height, GL_RGB,
	                    GL_UNSIGNED_BYTE, tex_data);

	return true;
}

void renderer::bind_texture2D(const texture2D &texture_info) noexcept
{
	glBindTextureUnit(TEX2D, texture_info.handle);
}

void renderer::create_texture3D(const int width, const int height,
                                const e_texture_format format,
                                const uint32_t layers,
                                texture3D_ &out_tex3d) noexcept
{
	GOODERT((layers > 0 && layers <= MAX_TEXTURE_LAYERS),
	        "Layers are out of bounds, you need at least one and max "
	            << MAX_TEXTURE_LAYERS << " and you specified: " << layers);

	glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &out_tex3d.handle);
	out_tex3d.width = width;
	out_tex3d.height = height;
	out_tex3d.format = format;
	out_tex3d.size = 0;
	out_tex3d.capacity = layers;

	set_texture_params(out_tex3d.handle);

	GLenum gl_format{get_gl_format(format)};

	constexpr int mipmaps = 1;
	glTextureStorage3D(out_tex3d.handle, mipmaps, gl_format, out_tex3d.width,
	                   out_tex3d.height, layers);
}

bool renderer::upload_texture(const texture3D_ tex3d, const uint32_t index,
                              const unsigned char *tex_data) noexcept
{
	// Layer is like index to a 2D texture in the 3D texture storage.
	const bool index_in_range = index >= 0 && index < MAX_TEXTURE_LAYERS;
	GOODERT((index_in_range),
	        "The layer is out of range of the storage, layer: " << index);
	if (!index_in_range)
	{
		LOG("Layer not in range");
		return false;
	}

	// How many layers the image should use, I think.
	constexpr int depth = 1;
	glTextureSubImage3D(tex3d.handle, 0, 0, 0, index, tex3d.width, tex3d.height,
	                    depth, GL_RGB, GL_UNSIGNED_BYTE, tex_data);

	return true;
}

bool renderer::upload_textures(const texture3D_ tex3d, const uint32_t offset,
                               const unsigned char **tex_data_arr,
                               const uint32_t count) noexcept
{
	for (uint32_t i{0}; i < count; ++i)
	{
		const uint32_t idx = i + offset;
		const bool success = upload_texture(tex3d, idx, tex_data_arr[i]);
		if (!success)
		{
			return false;
		}
	}

	return true;
}

void renderer::bind_texture3D(const texture3D_ tex3d) noexcept
{
	glBindTextureUnit(TEX3D, tex3d.handle);
}

// bool renderer::upload_objects(const float_view &vertices,
//                               const indices_view &indices, slot_ &used_slots,
//                               handle_ &out_handle) noexcept
// {
// 	GLuint vao;
// 	glCreateVertexArrays(1, &vao);

// 	constexpr int nr_handles = 2;
// 	GLuint buffer_handles[nr_handles];
// 	GLuint &vbo = buffer_handles[0];
// 	GLuint &ebo = buffer_handles[1];
// 	glCreateBuffers(nr_handles, buffer_handles);

// 	slot_ slot;
// 	if (!set_unused_slot(used_slots, slot))
// 	{
// 		LOG("No free slot, returning false");
// 		return false;
// 	}

// 	// vertices
// 	glNamedBufferStorage(vbo, vertices.bytes, vertices.data,
// 	                     GL_DYNAMIC_STORAGE_BIT);

// 	constexpr GLintptr position_offset = 0;
// 	constexpr GLsizei stride = 8 * sizeof(float);
// 	glVertexArrayVertexBuffer(vao, slot.used, vbo, position_offset, stride);

// 	glEnableVertexArrayAttrib(vao, ATTR_POS);
// 	glVertexArrayAttribFormat(vao, ATTR_POS, 3, GL_FLOAT, GL_FALSE, 0);
// 	glVertexArrayAttribBinding(vao, ATTR_POS, slot.used);

// 	glEnableVertexArrayAttrib(vao, ATTR_NORMAL);
// 	glVertexArrayAttribFormat(vao, ATTR_NORMAL, 3, GL_FLOAT, GL_FALSE,
// 	                          3 * sizeof(float));
// 	glVertexArrayAttribBinding(vao, ATTR_NORMAL, slot.used);

// 	glEnableVertexArrayAttrib(vao, ATTR_UV);
// 	glVertexArrayAttribFormat(vao, ATTR_UV, 2, GL_FLOAT, GL_FALSE,
// 	                          6 * sizeof(float));
// 	glVertexArrayAttribBinding(vao, ATTR_UV, slot.used);

// 	// indices
// 	glNamedBufferStorage(ebo, indices.bytes, indices.data, 0);
// 	glVertexArrayElementBuffer(vao, ebo);

// 	out_handle.id = vao;
// 	out_handle.used = slot;
// 	return true;
// }

void renderer::create_draw_commands(const uint32_t capacity,
                                    commands_ &out_commands) noexcept
{
	glCreateBuffers(1, &out_commands.handle);
	glNamedBufferStorage(out_commands.handle, capacity, nullptr,
	                     GL_DYNAMIC_STORAGE_BIT);

	out_commands.size = 0;
	out_commands.capacity = capacity;
}

void renderer::upload_draw_commands(const uint32_t offset,
                                    const command_view_ &commands,
                                    commands_ &out_commands) noexcept
{
	GOODERT((offset + commands.bytes <= out_commands.capacity),
	        "Trying to upload past cap");
	// GOODERT((offset >= out_commands.size),
	//         "Overwriting old data. If this is intentionel remove this");

	glNamedBufferSubData(out_commands.handle, offset, commands.bytes,
	                     commands.data);

	out_commands.size =
		MinEMath::max((offset + commands.bytes), out_commands.size);
}

bool renderer::update_draw_commands(
	const command_view_ &commands, const size_t bytes_offset,
	const renderer::commands_ &commands_handle) noexcept
{
	if (commands.bytes > commands_handle.capacity)
	{
		LOG("Can't fit that");
		return false;
	}

	glNamedBufferSubData(commands_handle.handle, bytes_offset, commands.bytes,
	                     commands.data);
	return true;
}

void renderer::use_draw_commands(const commands_ &handle) noexcept
{
	glBindBuffer(GL_DRAW_INDIRECT_BUFFER, handle.handle);
}

void renderer::create_model_matrices(const uint32_t capacity,
                                     model_matrices_ &out_handle) noexcept
{
	glCreateBuffers(1, &out_handle.handle);
	// Need nullptr when allocating more than that's being uploaded.
	// Otherwise it keeps reading past the data end of the data.
	glNamedBufferStorage(out_handle.handle, capacity, nullptr,
	                     GL_DYNAMIC_STORAGE_BIT);

	GOODERT((capacity < UBO_MAX_SIZE), "Can't fit that");

	out_handle.capacity = capacity;
	out_handle.size = 0;
}

void renderer::upload_model_matrices(const uint32_t offset,
                                     const float_view &models,
                                     model_matrices_ &handle) noexcept
{
	GOODERT((models.bytes > 0), "Tried to upload 0 bytes, this is meaningless");
	GOODERT(((offset + models.bytes) <= handle.capacity), "Over capacity");
	// GOODERT((offset >= handle.size),
	//         "Overwriting old data, remove this if it was intended");

	glNamedBufferSubData(handle.handle, offset, models.bytes, models.data);

	handle.size = MinEMath::max((offset + models.bytes), handle.size);
}

bool renderer::update_matrices(const model_matrices_ &models_handle,
                               const size_t byte_offset,
                               const float_view &new_data) noexcept
{
	const size_t end = byte_offset + new_data.bytes;
	if (end > models_handle.capacity)
	{
		LOG("This would write over capactity");
		return false;
	}

	glNamedBufferSubData(models_handle.handle, byte_offset, new_data.bytes,
	                     new_data.data);

	return true;
}

void renderer::use_matrices(const model_matrices_ &models_handle) noexcept
{
	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_MODELS, models_handle.handle);
}

bool renderer::add_instance_offset_attr(
	const handle_ &handle, slot_ &slots_used,
	slot_ &out_instance_offsets_slot) noexcept
{
	if (!set_unused_slot(slots_used, out_instance_offsets_slot))
	{
		LOG("No free out_instance_offsets_slot returning");
		return false;
	}

	glVertexArrayAttribFormat(handle.id, ATTR_INST_OFFSET, 3, GL_FLOAT, false,
	                          0);
	glVertexArrayBindingDivisor(handle.id, out_instance_offsets_slot.used, 1);
	glEnableVertexArrayAttrib(handle.id, ATTR_INST_OFFSET);
	glVertexArrayAttribBinding(handle.id, ATTR_INST_OFFSET,
	                           out_instance_offsets_slot.used);

	return true;
}

bool renderer::create_instance_offsets(const uint32_t capacity,
                                       instance_offsets_ &out_handle) noexcept
{
	glCreateBuffers(1, &out_handle.handle);
	glNamedBufferStorage(out_handle.handle, capacity, nullptr,
	                     GL_DYNAMIC_STORAGE_BIT);

	out_handle.size = 0;
	out_handle.capacity = capacity;

	return true;
}

bool renderer::upload_instance_offsets(const uint32_t offset,
                                       const float_view &offsets,
                                       instance_offsets_ &out_handle) noexcept
{
	GOODERT((offset + offsets.bytes <= out_handle.capacity),
	        "Trying to upload past cap");
	GOODERT((offsets.bytes > 0), "Tried uploading 0 bytes");
	// GOODERT((offset >= out_handle.size),
	//         "Overwriting old data, remove this if it's intentionell");

	glNamedBufferSubData(out_handle.handle, offset, offsets.bytes,
	                     offsets.data);

	out_handle.size += offsets.bytes;

	return true;
}

// This one should probably not take these args, but it works for now. Would
// rather have this one only take what it needs and add another func called
// "use_scene" which would bind all the things needed to render that scene
void renderer::use_instance_offsets(
	const state_ &state,
	const instance_offsets_ &instance_offsets_handle) noexcept
{
	glVertexArrayVertexBuffer(
		state.handle.id, state.instance_offsets_attribute.slot.used,
		instance_offsets_handle.handle, 0, 3 * sizeof(float));
}

void renderer::upload_models(state_ &state, const uint32_t vertices_offset,
                             const float_view &vertices,
                             const uint32_t indices_offset,
                             const uint_view_ &indices) noexcept
{
	// vertices
	GOODERT((state.base_attributes.capacity > 0),
	        "Base attributes havn't been init");
	GOODERT((vertices_offset >= state.base_attributes.size),
	        "Writing over old data, remove this if intentional");
	GOODERT(
		((vertices_offset + vertices.bytes) <= state.base_attributes.capacity),
		"Trying to upload vertices outside of capacity");
	glNamedBufferSubData(state.base_attributes.handle, vertices_offset,
	                     vertices.bytes, vertices.data);
	LOG("Uploaded vertices, bytes: " << vertices.bytes);

	// indices
	GOODERT((state.indices.capacity > 0), "Indices havn't been init");
	GOODERT((indices_offset >= state.indices.size),
	        "Writing over old data, remove this if it's intended");
	GOODERT(((indices_offset + indices.bytes) <= state.indices.capacity),
	        "Trying to upload indices outside capacity");
	glNamedBufferSubData(state.indices.handle, indices_offset, indices.bytes,
	                     indices.data);
	LOG("Uploaded indices, bytes: " << indices.bytes);
}

void renderer::draw_scene(const scene_ &scene) noexcept
{
	const int32_t nr_commands =
		scene.commands.size / sizeof(renderer::draw_command);
	glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, (void *)0,
	                            nr_commands, sizeof(renderer::draw_command));
}

void renderer::create_state(state_ &out_state) noexcept
{
	out_state = state_{handle_{},           slot_{},    vertex_attr_data_{},
	                   vertex_attr_data_{}, indices_{}, texture3D_{}};

	LOG("Warning! - Setting hardcoded capacities on render_state");
	glCreateVertexArrays(1, &out_state.handle.id);
	glCreateBuffers(1, &out_state.base_attributes.handle);
	glCreateBuffers(1, &out_state.indices.handle);

	GLuint &vao = out_state.handle.id;
	GLuint &vbo = out_state.base_attributes.handle;

	out_state.base_attributes.size = 0;
	out_state.base_attributes.capacity = 100000;

	GLuint &ebo = out_state.indices.handle;
	out_state.indices.size = 0;
	out_state.indices.capacity = 100000;

	CHECK(set_unused_slot(out_state.slots, out_state.base_attributes.slot),
	      "No free slot available");

	// vertices
	glNamedBufferStorage(vbo, out_state.base_attributes.capacity, nullptr,
	                     GL_DYNAMIC_STORAGE_BIT);

	constexpr GLintptr position_offset = 0;
	constexpr GLsizei stride = 8 * sizeof(float);
	glVertexArrayVertexBuffer(vao, out_state.base_attributes.slot.used, vbo,
	                          position_offset, stride);

	glEnableVertexArrayAttrib(vao, ATTR_POS);
	glVertexArrayAttribFormat(vao, ATTR_POS, 3, GL_FLOAT, GL_FALSE, 0);
	glVertexArrayAttribBinding(vao, ATTR_POS,
	                           out_state.base_attributes.slot.used);

	glEnableVertexArrayAttrib(vao, ATTR_NORMAL);
	glVertexArrayAttribFormat(vao, ATTR_NORMAL, 3, GL_FLOAT, GL_FALSE,
	                          3 * sizeof(float));
	glVertexArrayAttribBinding(vao, ATTR_NORMAL,
	                           out_state.base_attributes.slot.used);

	glEnableVertexArrayAttrib(vao, ATTR_UV);
	glVertexArrayAttribFormat(vao, ATTR_UV, 2, GL_FLOAT, GL_FALSE,
	                          6 * sizeof(float));
	glVertexArrayAttribBinding(vao, ATTR_UV,
	                           out_state.base_attributes.slot.used);

	glNamedBufferStorage(ebo, out_state.indices.capacity, nullptr,
	                     GL_DYNAMIC_STORAGE_BIT);
	glVertexArrayElementBuffer(vao, ebo);

	// -- TEMP BEGIN: creating rend_state's tex3D storage
	LOG("WARNING! TEMP! - Creating tex3D storage");
	constexpr const uint32_t tex_size = 1024;
	constexpr const uint32_t tex_storage_size = 3;
	renderer::create_texture3D(tex_size, tex_size,
	                           renderer::e_texture_format::RGBA8,
	                           tex_storage_size, out_state.tex_storage);
	// -- TEMP END

	//-- TEMP BEGIN: creating/adding instance offsets attrib
	LOG("WARNING! TEMP! - Adding instance offset attrib when adding scene");
	renderer::add_instance_offset_attr(
		out_state.handle, out_state.slots,
		out_state.instance_offsets_attribute.slot);
	//-- TEMP END
}

void renderer::create_scene(const scene_input_ &scene_input,
                            scene_ &out_scene) noexcept
{
	create_texture_map(scene_input.texture_cap, out_scene.tex_map);
	create_model_matrices(scene_input.model_matrices_cap,
	                      out_scene.model_matrices);
	create_draw_commands(scene_input.commands_cap, out_scene.commands);
	create_instance_offsets(scene_input.instance_offsets_cap,
	                        out_scene.instance_offsets);
}

void renderer::upload_scene(const scene_data_ &scene_data,
                            scene_ &scene) noexcept
{
	upload_texture_map_data(scene.tex_map, 0, scene_data.tex.bytes,
	                        scene_data.tex.data);
	upload_model_matrices(0, scene_data.model_matrices, scene.model_matrices);
	upload_draw_commands(0, scene_data.commands, scene.commands);
	upload_instance_offsets(0, scene_data.instance_offsets,
	                        scene.instance_offsets);
}

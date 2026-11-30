#include "renderer.h"
#include "../glslSemantics.h"
#include "../macros.h"
#include "../util/util.h"
#include <bit>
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

bool set_unused_slot(renderer::slots &slots, renderer::slots &out_slot) noexcept
{
	uint16_t slots_left = static_cast<uint16_t>(std::countl_zero(slots.used));
	if (slots_left == 0)
	{
		LOG("No free slot, setting out_slot to 0");
		out_slot.used = 0;
		return false;
	}

	out_slot.used = 16 - slots_left;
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

constexpr bool get_texture_format(const int nr_channels,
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

constexpr GLenum get_gl_format(const renderer::texture_format format) noexcept
{
	GLenum gl_format{GL_RGBA8};
	switch (format)
	{
	case (renderer::texture_format)0: // Incase I want to switch name.
	                                  // Invalid/None/etc.
	{
		LOG("Invalid format, using RGBA8");
	}
	break;
	case renderer::texture_format::RGBA8:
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

renderer::texture_map_ubo
renderer::create_texture_map_ubo(const size_t layers) noexcept
{
	GLuint tex_map;
	glCreateBuffers(1, &tex_map);
	// Each element in an array in ubo that uses std140 is 16 bytes
	glNamedBufferStorage(tex_map, 16 * layers, nullptr, GL_DYNAMIC_STORAGE_BIT);
	return {.handle = tex_map};
}

void renderer::use_texture_map_ubo(const texture_map_ubo tex_map_ubo) noexcept
{
	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_TEXTURE_MAP, tex_map_ubo.handle);
}

void renderer::upload_texture_map_data(
	const renderer::texture_map_ubo tex_map_ubo, const size_t offset,
	const size_t bytes, const uint32_t *data) noexcept
{
	glNamedBufferSubData(tex_map_ubo.handle, offset, bytes, data);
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
	get_texture_format(nr_channels, format);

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
                                const texture_format format,
                                const uint32_t layers,
                                texture3D &out_tex3d) noexcept
{
	GOODERT((layers > 0 && layers <= MAX_TEXTURE_LAYERS),
	        "Layers are out of bounds, you need at least one and max "
	            << MAX_TEXTURE_LAYERS << " and you specified: " << layers);

	glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &out_tex3d.handle);
	out_tex3d.width = width;
	out_tex3d.height = height;
	out_tex3d.format = format;
	out_tex3d.layers = layers;

	set_texture_params(out_tex3d.handle);

	GLenum gl_format{get_gl_format(format)};

	constexpr int mipmaps = 1;
	glTextureStorage3D(out_tex3d.handle, mipmaps, gl_format, out_tex3d.width,
	                   out_tex3d.height, layers);
}

bool renderer::upload_texture(const texture3D tex3d, const uint32_t index,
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

bool renderer::upload_textures(const texture3D tex3d, const uint32_t offset,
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

void renderer::bind_texture3D(const texture3D tex3d) noexcept
{
	glBindTextureUnit(TEX3D, tex3d.handle);
}

bool renderer::upload_objects(const float_view &vertices,
                              const indices_view &indices, slots &used_slots,
                              handle &out_handle) noexcept
{
	GLuint vao;
	glCreateVertexArrays(1, &vao);

	constexpr int nr_handles = 2;
	GLuint buffer_handles[nr_handles];
	GLuint &vbo = buffer_handles[0];
	GLuint &ebo = buffer_handles[1];
	glCreateBuffers(nr_handles, buffer_handles);

	slots slot;
	if (!set_unused_slot(used_slots, slot))
	{
		LOG("No free slot, returning false");
		return false;
	}

	// vertices
	glNamedBufferStorage(vbo, vertices.bytes, vertices.data,
	                     GL_DYNAMIC_STORAGE_BIT);

	constexpr GLintptr position_offset = 0;
	constexpr GLsizei stride = 8 * sizeof(float);
	glVertexArrayVertexBuffer(vao, slot.used, vbo, position_offset, stride);

	glEnableVertexArrayAttrib(vao, ATTR_POS);
	glVertexArrayAttribFormat(vao, ATTR_POS, 3, GL_FLOAT, GL_FALSE, 0);
	glVertexArrayAttribBinding(vao, ATTR_POS, slot.used);

	glEnableVertexArrayAttrib(vao, ATTR_NORMAL);
	glVertexArrayAttribFormat(vao, ATTR_NORMAL, 3, GL_FLOAT, GL_FALSE,
	                          3 * sizeof(float));
	glVertexArrayAttribBinding(vao, ATTR_NORMAL, slot.used);

	glEnableVertexArrayAttrib(vao, ATTR_UV);
	glVertexArrayAttribFormat(vao, ATTR_UV, 2, GL_FLOAT, GL_FALSE,
	                          6 * sizeof(float));
	glVertexArrayAttribBinding(vao, ATTR_UV, slot.used);

	// indices
	glNamedBufferStorage(ebo, indices.bytes, indices.data, 0);
	glVertexArrayElementBuffer(vao, ebo);

	out_handle.id = vao;
	out_handle.used = slot;
	return true;
}

renderer::commands_handle
renderer::upload_draw_commands(const command_view &commands) noexcept
{
	// upload draw commands
	GLuint indirect_commands;
	glCreateBuffers(1, &indirect_commands);
	glNamedBufferStorage(indirect_commands, commands.bytes, commands.data,
	                     GL_DYNAMIC_STORAGE_BIT);

	return {.handle = indirect_commands, .capacity = commands.bytes};
}

bool renderer::update_draw_commands(
	const command_view &commands, const size_t bytes_offset,
	const renderer::commands_handle &commands_handle) noexcept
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

void renderer::use_draw_commands(const commands_handle &handle) noexcept
{
	glBindBuffer(GL_DRAW_INDIRECT_BUFFER, handle.handle);
}

bool renderer::upload_matrices(const float_view &models,
                               matrices_handle &out_handle) noexcept
{
	GLuint models_handle;
	glCreateBuffers(1, &models_handle);
	// Need nullptr when allocating more than that's being uploaded.
	// Otherwise it keeps reading past the data end of the data.
	glNamedBufferStorage(models_handle, UBO_MAX_SIZE, nullptr,
	                     GL_DYNAMIC_STORAGE_BIT);

	if (models.bytes > UBO_MAX_SIZE)
	{
		LOG("Can't fit that");
		return false;
	}

	glNamedBufferSubData(models_handle, 0, models.bytes, models.data);

	out_handle.handle = models_handle;
	out_handle.capacity = UBO_MAX_SIZE;
	out_handle.size = models.bytes;

	return true;
}

bool renderer::update_matrices(const matrices_handle &models_handle,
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

void renderer::use_matrices(const matrices_handle &models_handle) noexcept
{
	glBindBufferBase(GL_UNIFORM_BUFFER, BLOCK_MODELS, models_handle.handle);
}

bool renderer::add_instance_offset_attr(
	const handle &handle, slots &slots_used,
	slots &out_instance_offsets_slot) noexcept
{
	slots slot;
	if (!set_unused_slot(slots_used, slot))
	{
		LOG("No free slot returning");
		return false;
	}

	glVertexArrayAttribFormat(handle.id, ATTR_INST_OFFSET, 3, GL_FLOAT, false,
	                          0);
	glVertexArrayBindingDivisor(handle.id, slot.used, 1);
	glEnableVertexArrayAttrib(handle.id, ATTR_INST_OFFSET);
	glVertexArrayAttribBinding(handle.id, ATTR_INST_OFFSET, slot.used);

	out_instance_offsets_slot = slot;
	return true;
}

bool renderer::upload_instance_offsets(
	const float_view &offsets, instance_offsets_handle &out_handle) noexcept
{
	GLuint instance_offsets;
	glCreateBuffers(1, &instance_offsets);
	glNamedBufferStorage(instance_offsets, offsets.bytes, offsets.data, 0);
	out_handle.handle = instance_offsets;
	return true;
}

void renderer::use_instance_offsets(
	const handle &handle, const slots &instance_offset_slot,
	const instance_offsets_handle &instance_offsets_handle) noexcept
{
	glVertexArrayVertexBuffer(handle.id, instance_offset_slot.used,
	                          instance_offsets_handle.handle, 0,
	                          3 * sizeof(float));
}

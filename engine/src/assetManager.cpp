#include "assetManager.h"
#include "macros.h"
#include "util/util.h"
#include <algorithm>

#define STB_IMAGE_IMPLEMENTATION
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <stb_image.h>
#include <string_view>
#include <vector>

namespace // Helpers
{
bool load_asset(const char *const file, am::mesh_data_ &out_mesh_data,
                std::vector<am::mesh_handle_> &mesh_handles,
                am::model_handle_ &model_handle) noexcept
{
	LOG("Integrated loader, loading: " << file);

	Assimp::Importer importer;
	// @Warning: Triangulate doesn't work on points and lines
	constexpr unsigned int process_flags =
		aiProcess_Triangulate | aiProcess_OptimizeMeshes |
		aiProcess_JoinIdenticalVertices | aiProcess_FindInvalidData |
		aiProcess_ValidateDataStructure |
		aiProcess_OptimizeGraph; // aiProcess_PreTransformVertices;
	if (!importer.ValidateFlags(process_flags))
	{
		LOG("process flags for importing are invalid");
		return false;
	}

	const aiScene *scene_node = importer.ReadFile(file, process_flags);
	std::string error = importer.GetErrorString();
	if (scene_node == nullptr)
	{
		LOG("Error reading file: " << error);
		return false;
	}

	// int model_base_index{0};
	for (uint32_t mesh_idx{0}; mesh_idx < scene_node->mNumMeshes; ++mesh_idx)
	{
		am::mesh_handle_ mesh_handle{};
		mesh_handle.base_vertex = out_mesh_data.vertices.size();
		mesh_handle.first_index = out_mesh_data.indices.size();

		aiMesh *ai_mesh = scene_node->mMeshes[mesh_idx];

		// Need this before resize so we know where to copy the new mem to
		size_t mesh_vertex_offset = out_mesh_data.vertices.size();
		size_t mesh_index_offset = out_mesh_data.indices.size();

		out_mesh_data.vertices.resize(out_mesh_data.vertices.size() +
		                              (size_t)ai_mesh->mNumVertices);
		out_mesh_data.indices.resize(out_mesh_data.indices.size() +
		                             ai_mesh->mNumFaces * 3);

		for (uint32_t i{0}; i < ai_mesh->mNumVertices; ++i)
		{
			vertex v{};
			v.pos[0] = ai_mesh->mVertices[i].x;
			v.pos[1] = ai_mesh->mVertices[i].y;
			v.pos[2] = ai_mesh->mVertices[i].z;
			v.normal[0] = ai_mesh->mNormals[i].x;
			v.normal[1] = ai_mesh->mNormals[i].y;
			v.normal[2] = ai_mesh->mNormals[i].z;
			v.uv[0] = ai_mesh->mTextureCoords[0][i].x;
			v.uv[1] = ai_mesh->mTextureCoords[0][i].y;
			out_mesh_data.vertices[mesh_vertex_offset + i] = v;
		}

		for (uint32_t triangle_idx{0}; triangle_idx < ai_mesh->mNumFaces;
		     ++triangle_idx)
		{
			for (int idx_in_triangle{0}; idx_in_triangle < 3; ++idx_in_triangle)
			{
				aiFace triangle_primitive = ai_mesh->mFaces[triangle_idx];
				const size_t triangle_base_idx =
					mesh_index_offset + (triangle_idx * 3);
				out_mesh_data.indices[triangle_base_idx + idx_in_triangle] =
					triangle_primitive.mIndices[idx_in_triangle];
			}
		}

		// If it has multiple meshes we need to count to offset the index value
		// model_base_index += ai_mesh->mNumVertices;

		mesh_handle.index_count =
			out_mesh_data.indices.size() - mesh_handle.first_index;

		mesh_handles.push_back(mesh_handle);

		++model_handle.mesh_count;
	}

	return true;
}

void parse_scene(std::ifstream &file_stream,
                 am::scene_data_ &out_scene) noexcept
{
	std::string_view line_view{};
	std::string_view token{};
	std::string line{};
	while (std::getline(file_stream, line))
	{
		line_view = line;
		size_t delim_idx = line_view.find_first_of(" ");
		token = line_view.substr(0, delim_idx);

		// Didn't find delim: skip to next line
		if (std::string_view::npos == delim_idx)
		{
			continue;
		}

		// Parse token. Pack char tokens into uint32_t to use switch
		switch (util::pack_as_int(token.data(), (int)delim_idx))
		{
		case util::pack_as_int("sid", 3):
		{
			// It's not used for anything right now.
			LOG("Ignoring sid id");
			// util::set_values(delim_idx, line, &new_scene.id, " ", 1);
		}
		break;

		case util::pack_as_int("#", 1):
			break;

		case util::pack_as_int("\r", 1):
			break;

		case util::pack_as_int("o", 1):
		{
			// Multiples objects with the same id is allowd: same mesh data but
			// seperate instance groups
			uint32_t mesh_idx{};
			util::set_values(delim_idx, line, &mesh_idx, " ", 1);
			out_scene.objects_data.ids.push_back(mesh_idx);
			uint32_t texture_idx{};
			util::set_values(delim_idx, line, &texture_idx, " ", 1);
			out_scene.objects_data.texture_map.push_back(texture_idx);
			std::vector<float> &vertices = out_scene.objects_data.positions;
			uint32_t instance_count{0};

			while (true)
			{
				++instance_count;
				float pos[3];

				bool consumed_line =
					util::set_values(delim_idx, line, &pos[0], " /", 3);

				vertices.push_back(pos[0]);
				vertices.push_back(pos[1]);
				vertices.push_back(pos[2]);

				if (consumed_line)
				{
					break;
				}
			}

			out_scene.objects_data.instance_counts.push_back(instance_count);
		}
		break;

		case util::pack_as_int("sp", 2):
		{
			util::set_values(delim_idx, line, &out_scene.start_pos[0], " /", 3);
		}
		break;

		case util::pack_as_int("gp", 2):
		{
			util::set_values(delim_idx, line, &out_scene.goal_pos[0], " /", 3);
		}
		break;

		default:
			break;
		}
	}
}

// Parses file from disk, appending vertices and indices to models_data, writes
// model_handle to handles[idx]. Creates handle based on models_data.
void load_model_file(const char *const file, am::mesh_data_ &out_mesh_data,
                     std::vector<am::mesh_handle_> &mesh_handles,
                     std::vector<am::model_handle_> &model_handles) noexcept
{
	// am::mesh_handle_ &mh = mesh_handles[mesh_handle_idx];
	// mh.first_index = static_cast<uint32_t>(out_mesh_data.indices.size());
	// mh.base_vertex = static_cast<uint32_t>(out_mesh_data.vertices.size());

	am::model_handle_ model_handle{};
	// We have not yet pushed this model, so it gets idx = size
	model_handle.first_mesh_handle_idx = mesh_handles.size();

	load_asset(file, out_mesh_data, mesh_handles, model_handle);

	model_handles.push_back(model_handle);

	// mh.index_count =
	// 	static_cast<uint32_t>(out_mesh_data.indices.size() - mh.first_index);
}

constexpr void set_bytes(am::mesh_data_ &mesh_data) noexcept
{
	mesh_data.vertices_bytes =
		mesh_data.vertices.size() * sizeof(mesh_data.vertices[0]);
	mesh_data.indices_bytes =
		mesh_data.indices.size() * sizeof(mesh_data.indices[0]);
}

} // namespace

void am::delete_state(am_state_ *state) noexcept
{
	LOG("deleting am_state - setting it to a default constructed am_state");
	*state = am_state_{};
}

void am::copy_state(am_state_ *dst, am_state_ *src) noexcept
{
	LOG("Copying am_state_");
	*dst = *src;
}

bool am::load_models(const char *const files[], const uint32_t file_count,
                     mesh_data_ &out_mesh_data, am_state_ &am_state) noexcept
{
	for (uint32_t i{0}; i < file_count; ++i)
	{
		// Create & Push model file
		const char *file = *(files + i);
		file_ model_file{};
		model_file.len = (uint32_t)std::string_view{file}.length();
		std::memcpy(model_file.name, file, model_file.len);
		am_state.model_files.push_back(model_file);

		LOG("loading model from file: " << model_file.name);
		load_model_file(file, out_mesh_data, am_state.mesh_handles,
		                am_state.model_handles);
	}

	set_bytes(out_mesh_data);

	return true;
}

// void am::reload_models(am_state_ &state,
//                        am::mesh_data_ &out_models_data) noexcept
// {
// 	for (uint32_t i{0}; i < state.model_files.size(); ++i)
// 	{
// 		const am::file_ &model_file = state.model_files[i];
// 		load_model_file(model_file.name, out_models_data, i,
// 		                state.mesh_handles);
// 	}

// 	set_bytes(out_models_data);
// }

bool am::load_scene(const char *const file, am_state_ &am_state) noexcept
{
	LOG("Loading scene" << file);
	scene_data_ new_scene{};

	// Save the file path. Later this should be relative to some parent.
	file_ new_file{};
	new_file.len = (uint32_t)std::string_view{file}.length(); // Stress code
	GOODERT((new_file.len < std::size(new_file.name)),
	        "Not supporting that long of a file");
	std::memcpy(new_file.name, file, new_file.len);
	am_state.scenes.files.push_back(new_file);

	std::ifstream file_stream{file, std::ios::binary};
	if (!file_stream.is_open())
	{
		LOG("Failed to load scene: " << file);
		return false;
	}

	parse_scene(file_stream, new_scene);

	file_stream.close();
	am_state.scenes.data.push_back(new_scene);
	return true;
}

// bool am::reload_scene(scene_data_ &scene_data, const file_ &file) noexcept
// {
// 	std::string file_path{file.name, file.len};
// 	LOG("Reloading scene: " << file_path);
// 	std::ifstream file_stream{file_path, std::ios::binary};
// 	if (!file_stream.is_open())
// 	{
// 		LOG("Failed to reload scene: " << file_path);
// 		return false;
// 	}

// 	// Reset scene data
// 	scene_data = scene_data_{};
// 	parse_scene(file_stream, scene_data);

// 	file_stream.close();

// 	return true;
// }

bool am::load_texture(const char *texture_path,
                      const unsigned char **out_data) noexcept
{
	int width, height, nr_channels;
	*out_data = stbi_load(texture_path, &width, &height, &nr_channels, 0);

	if (*out_data == nullptr)
	{
		LOG("Couldn't load texture from: " << texture_path);
		return false;
	}

	return true;
}

bool am::load_textures(am::am_state_ &state,
                       const char *const in_texture_paths[],
                       const size_t texture_count,
                       const unsigned char *out_texture_data_arr[]) noexcept
{
	for (size_t i{0}; i < texture_count; ++i)
	{
		const unsigned char *data{};

		am::file_ tex_file{};
		tex_file.len = (uint32_t)std::string_view{in_texture_paths[i]}.length();
		std::memcpy(tex_file.name, in_texture_paths[i], tex_file.len);
		state.texture_files.push_back(tex_file);

		load_texture(in_texture_paths[i], &data);
		out_texture_data_arr[i] = data;
	}

	return true;
}

void am::free_texture(const unsigned char *texture_data) noexcept
{
	stbi_image_free((void *)texture_data);
}

void am::free_textures(const unsigned char *texture_data_arr[],
                       const uint32_t count) noexcept
{
	for (uint32_t i{0}; i < count; ++i)
	{
		free_texture(texture_data_arr[i]);
	}
}

int32_t am::get_scene_idx(const am_state_ &state,
                          const char *scene_file) noexcept
{
	const auto &begin = state.scenes.files.begin();
	const auto &end = state.scenes.files.end();
	auto it = std::find_if(
		begin, end, [&scene_file](const file_ &file)
		{ return std::string_view{file.name, file.len} == scene_file; });

	const bool scene_is_loaded = (it != end);
	int32_t scene_idx = static_cast<int32_t>(it - begin);
	return scene_is_loaded ? scene_idx : -1;
}

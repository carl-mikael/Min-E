#pragma once

#include <cstdint>
#include <vector>

// Asset manager
namespace am
{
// TODO use something like this later
// inline constexpr const char models_path[] = "asset/model";
// inline constexpr const char textures_path[] = "asset/model";
// inline constexpr const char scenes_path[] = "asset/scene";
// inline constexpr const char scene_ending[] = ".sid";

// Right now I'm assuming vertex layout & attributes. Not a big fan of this but
// due to deadlines I'll do it for now.
// Don't want to decide which types the user should use, so I'm keeping it
// generic.
struct vertex
{
	float pos[3];
	float normal[3];
	float uv[2];
};

struct model_data_sizes
{
	size_t vertices_size;
	size_t indices_size;
};

struct models_data
{
	// @TODO: AGHHHHHHHH, create arena for asset manager. Don't use std::vector.
	// Replace std::vector.
	std::vector<vertex> vertices;
	std::vector<uint32_t> indices;
	// keep forgetting to get this and just using vertices.size(). So I'm adding
	// it here.
	model_data_sizes bytes;
};

struct model_handle
{
	uint32_t index_count;
	uint32_t first_index;
	uint32_t base_vertex;
};

struct model_handles_
{
	std::vector<model_handle> handles;
};

using mesh_id_t = uint32_t;

struct objects_data
{
	// Mesh Ids
	std::vector<mesh_id_t> ids;
	// How many instances per id. First index, is nr inctences for the first id
	std::vector<uint32_t> instance_counts;
	// First position for each obj is transform translation, the other are
	// instance offsets
	std::vector<float> positions;
	// Only one texture per model right now
	std::vector<uint32_t> texture_map;
};

struct file_
{
	// Can be shorter when you make it relative to parent dir (model/scene)
	char name[50];
	uint32_t len;
	unsigned long long last_write_opaque;
#define m_get_last_write(file)                                                 \
	(*reinterpret_cast<std::filesystem::file_time_type *>(                     \
		&file.last_write_opaque))
	bool is_dirty;
};

struct scene_data_
{
	objects_data objects_data;
	float start_pos[3];
	float goal_pos[3];
};

struct scenes_data_
{
	std::vector<scene_data_> data;
	std::vector<file_> files;
};

struct scene_handle_
{
	uint32_t value;
};

struct am_state_
{
	model_handles_ model_handles;
	std::vector<file_> model_files;
	scenes_data_ scenes;
	std::vector<file_> texture_files;
};

void delete_state(am_state_ *state) noexcept;

void copy_state(am_state_ *dst, am_state_ *src) noexcept;

inline constexpr const float *get_data(const vertex &vert) noexcept
{
	return vert.pos;
}

inline constexpr const model_data_sizes
get_bytes(const models_data &md) noexcept
{
	return {.vertices_size = md.vertices.size() * sizeof(md.vertices[0]),
	        .indices_size = md.indices.size() * sizeof(md.indices[0])};
}

// Load model assets from disk. Creates a new am::file_ in
// am::am_state_::model_files per model file, and a new am::model_handle in
// am::am_state_::model_handles::handles
bool load_models(const char *const in_model_files[], const uint32_t file_count,
                 models_data &out_models, am_state_ &am_state) noexcept;

// Iterates over the saved model files and reuses the model handles.
void reload_models(am_state_ &state, am::models_data &out_models_data) noexcept;

// Load scene data from disk
bool load_scene(const char *const in_scene_file, am_state_ &am_state) noexcept;

bool reload_scene(scene_data_ &scene_data, const file_ &file) noexcept;

bool load_texture(const char *texture_path,
                  const unsigned char **out_data) noexcept;

bool load_textures(am::am_state_ &state, const char *const in_texture_files[],
                   const size_t texture_count,
                   const unsigned char *out_texture_data_arr[]) noexcept;

void free_texture(const unsigned char *texture_data) noexcept;

void free_textures(const unsigned char *texture_data_arr[],
                   const uint32_t count) noexcept;

int32_t get_scene_idx(const am_state_ &state, const char *scene_file) noexcept;

[[nodiscard]]
inline constexpr scene_data_ &get_scene(am_state_ &state,
                                        const scene_handle_ handle) noexcept
{
	return state.scenes.data[handle.value];
}

[[nodiscard]]
inline constexpr file_ &get_scene_file(am_state_ &state,
                                       const scene_handle_ handle) noexcept
{
	return state.scenes.files[handle.value];
}

[[nodiscard]]
inline constexpr decltype(model_handles_::handles) &
get_model_handles(am_state_ &state) noexcept
{
	return state.model_handles.handles;
}

// [[nodiscard]]
// inline constexpr decltype() &
// get_model_data(am_state_ &state, const model_handle model_handle) noexcept
// {
//     return state.
// }

} // namespace am

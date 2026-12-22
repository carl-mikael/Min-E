#include "sceneGraph.h"

#include "core/types.h"
#include "util/math.h"

namespace
{

struct extremes_
{
	float x_min;
	float x_max;
	float y_min;
	float y_max;
	float z_min;
	float z_max;
};

constexpr extremes_ get_extremes(const vertex *const vertices,
                                 const uint32_t vertex_count) noexcept
{
	extremes_ extremes{};

	for (uint32_t v_idx{0}; v_idx < vertex_count; ++v_idx)
	{
		auto &vertex = *(vertices + v_idx);
		extremes.x_min = MinEMath::min(extremes.x_min, vertex.pos[0]);

		extremes.x_max = MinEMath::max(extremes.x_max, vertex.pos[0]);

		extremes.y_min = MinEMath::min(extremes.y_min, vertex.pos[1]);

		extremes.y_max = MinEMath::max(extremes.y_max, vertex.pos[1]);

		extremes.z_min = MinEMath::min(extremes.z_min, vertex.pos[2]);

		extremes.z_max = MinEMath::max(extremes.z_max, vertex.pos[2]);
	}

	return extremes;
}

constexpr cuboid_ convert_to_rect(const extremes_ &extremes) noexcept
{
	const vec3_ center{(extremes.x_max + extremes.x_min) * 0.5f,
	                   (extremes.y_max + extremes.y_min) * 0.5f,
	                   (extremes.z_max + extremes.z_min) * 0.5f};

	const float half_width = (extremes.x_max - extremes.x_min) * 0.5f;
	const float half_height = (extremes.y_max - extremes.y_min) * 0.5f;
	const float half_depth = (extremes.z_max - extremes.z_min) * 0.5f;

	return cuboid_{center, vec3_{half_width, half_height, half_depth}};
}

constexpr extremes_ convert_to_extremes(const cuboid_ &aabb) noexcept
{
	extremes_ extremes{};
	extremes.x_max = aabb.center.x + aabb.half_size.x;
	extremes.x_min = aabb.center.x - aabb.half_size.x;

	extremes.y_max = aabb.center.y + aabb.half_size.y;
	extremes.y_min = aabb.center.y - aabb.half_size.y;

	extremes.z_max = aabb.center.z + aabb.half_size.z;
	extremes.z_min = aabb.center.z - aabb.half_size.z;

	return extremes;
}

constexpr void build_extremes(extremes_ &extremes,
                              const extremes_ &in_other) noexcept
{
	extremes.x_max = MinEMath::max(extremes.x_max, in_other.x_max);
	extremes.x_min = MinEMath::min(extremes.x_min, in_other.x_min);
	extremes.y_max = MinEMath::max(extremes.y_max, in_other.y_max);
	extremes.y_min = MinEMath::min(extremes.y_min, in_other.y_min);
	extremes.z_max = MinEMath::max(extremes.z_max, in_other.z_max);
	extremes.z_min = MinEMath::min(extremes.z_min, in_other.z_min);
}

} // namespace

cuboid_ sceneGraph::get_aabb(const vertex *const vertices,
                             const uint32_t vertex_count) noexcept
{
	const extremes_ extremes = get_extremes(vertices, vertex_count);
	return convert_to_rect(extremes);
}

cuboid_ sceneGraph::get_combined_aabb(const cuboid_ *const abbs,
                                      uint32_t abbs_count) noexcept
{
	extremes_ extremes{};

	for (uint32_t i{0}; i < abbs_count; ++i)
	{
		const auto &cuboid = *(abbs + i);
		const extremes_ cuboid_extremes = convert_to_extremes(cuboid);
		build_extremes(extremes, cuboid_extremes);
	}

	cuboid_ combined_aabb = convert_to_rect(extremes);
	return combined_aabb;
}

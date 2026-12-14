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
	}

	return extremes;
}

constexpr sceneGraph::rect_ convert_to_rect(const extremes_ &extremes) noexcept
{
	const sceneGraph::vec2_ center{(extremes.x_max + extremes.x_min) * 0.5f,
	                               (extremes.y_max + extremes.y_min) * 0.5f};

	const float width = (extremes.x_max - extremes.x_min);
	const float height = (extremes.y_max - extremes.y_min);

	return sceneGraph::rect_{center, width, height};
}

constexpr extremes_ convert_to_extremes(const sceneGraph::rect_ &rect) noexcept
{
	extremes_ extremes{};
	extremes.x_max = rect.center.x + (rect.width * 0.5f);
	extremes.x_min = rect.center.x - (rect.width * 0.5f);

	extremes.y_max = rect.center.y + (rect.height * 0.5f);
	extremes.y_min = rect.center.y - (rect.height * 0.5f);

	return extremes;
}

constexpr void build_extremes(extremes_ &extremes,
                              const extremes_ &in_other) noexcept
{
	extremes.x_max = MinEMath::max(extremes.x_max, in_other.x_max);
	extremes.x_min = MinEMath::min(extremes.x_min, in_other.x_min);
	extremes.y_max = MinEMath::max(extremes.y_max, in_other.y_max);
	extremes.y_min = MinEMath::min(extremes.y_min, in_other.y_min);
}

} // namespace

constexpr sceneGraph::rect_
sceneGraph::get_aabb(const vertex *const vertices,
                     const uint32_t vertex_count) noexcept
{
	const extremes_ extremes = get_extremes(vertices, vertex_count);
	return convert_to_rect(extremes);
}

constexpr sceneGraph::rect_
sceneGraph::get_combined_aabb(const rect_ *const abbs,
                              uint32_t abbs_count) noexcept
{
	extremes_ extremes{};

	for (uint32_t r_idx{0}; r_idx < abbs_count; ++r_idx)
	{
		const auto &rect = *(abbs + r_idx);
		const extremes_ rect_extremes = convert_to_extremes(rect);
		build_extremes(extremes, rect_extremes);
	}

	rect_ combined_aabb = convert_to_rect(extremes);
	return combined_aabb;
}

#pragma once

#include "core/types.h"

#include <cstdint>

namespace sceneGraph
{

cuboid_ get_aabb(const vertex *const vertices,
                 const uint32_t vertex_count) noexcept;

cuboid_ get_combined_aabb(const cuboid_ *const abbs,
                          uint32_t abbs_count) noexcept;

} // namespace sceneGraph

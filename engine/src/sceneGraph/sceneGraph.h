#pragma once

#include "core/types.h"

#include <cstdint>

namespace sceneGraph
{

constexpr rect_ get_aabb(const vertex *const vertices,
                         const uint32_t vertex_count) noexcept;

constexpr rect_ get_combined_aabb(const rect_ *const abbs,
                                  uint32_t abbs_count) noexcept;

} // namespace sceneGraph

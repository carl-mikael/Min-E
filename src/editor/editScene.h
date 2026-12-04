#pragma once

namespace core
{
struct entity_state_;
}

namespace editor
{
void write_state(const core::entity_state_ *in_entity_state,
                 const char *const file) noexcept;
}

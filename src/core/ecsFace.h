#pragma once

// #include <cstdint>

// namespace MinE
// {
// struct engine_state_;
// struct entity_state_;
// } // namespace MinE

// namespace core
// {

// struct transform_comp
// {
// 	// glm::mat4
// 	alignas(16) unsigned char value[64];
// };

// struct mesh_comp
// {
// 	// renderer::draw_command. Might make it redirect instead.
// 	alignas(4) unsigned char value[20];
// };

// struct texture_comp
// {
// 	// index to texture in storage3D
// 	uint32_t value;
// };

// void create_entity_state(MinE::entity_state_ &entity_state,
//                          const size_t max_entities) noexcept;

// void add_entity(MinE::engine_state_ *state, const uint32_t mesh_idx,
//                 const uint32_t texture_idx) noexcept;

//} // namespace core

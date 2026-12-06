#pragma once

#include <cstdint>
namespace old_input
{
struct old_input_owner
{
	uint32_t id;
};

void get_owner(old_input_owner &out_owner) noexcept;
bool bind_key(old_input_owner owner, int key, int state_mask, void *arg_data,
              void (*action_func)(void *, int new_state)) noexcept;
int get_key_state(int key) noexcept;
bool execute_action(int key, int new_state) noexcept;

} // namespace old_input

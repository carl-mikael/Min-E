#pragma once

#include "../src/input/new_input.h"
#include "../src/macros.h"
#include "../src/renderer/renderer.h"
#include "../src/util/arena.h"
#include "../src/util/ecs.h"
#include "glm/ext/vector_float3.hpp"
#include "glm/gtc/type_ptr.hpp"

#include <cassert>
#include <cstdint>

using namespace new_input;

enum class input_action : uint8_t
{
	YAxis = 14,
	XAxis = 0,
	Pause = 3,
};

void handle_input(const new_input::dirty_actions_t &actions)
{
	for (auto &action_data : actions)
	{
		switch (action_data.action)
		{
		case (state_idx)input_action::YAxis:
		{
			LOG("YAxis!");
		}
		break;
		case (state_idx)input_action::Pause:
		{
			LOG("Pause!");
		}
		break;
		default:
		{
			LOG("Not implemented");
		}
		break;
		}
	}
}

int main(int, char **)
{
	action_owner player1 = get_new_owner();

	// Key, When it should be marked as changed, State, Effect, initial
	// state
	meta_key forward{
		player1,
		(key_state_t)key_state::Pressed | (key_state_t)key_state::Released,
		(state_idx)input_action::YAxis, action_effect::Positive, key_state::Up};
	meta_key backward{
		player1,
		(key_state_t)key_state::Pressed | (key_state_t)key_state::Released,
		(state_idx)input_action::YAxis, action_effect::Negative, key_state::Up};
	meta_key right{
		player1,
		(key_state_t)key_state::Pressed | (key_state_t)key_state::Released,
		(state_idx)input_action::XAxis, action_effect::Positive, key_state::Up};
	meta_key left{
		player1,
		(key_state_t)key_state::Pressed | (key_state_t)key_state::Released,
		(state_idx)input_action::XAxis, action_effect::Negative, key_state::Up};

	bind(key::Up, forward);
	bind(key::W, forward);
	bind(key::S, backward);
	bind(key::D, right);
	bind(key::A, left);

	// Simulate platform sending key
	GOODERT((!is_dirty((state_idx)input_action::YAxis)), "Shouldn't be dirty");
	process_callback(key::W, key_state::Pressed);
	GOODERT((is_dirty((state_idx)input_action::YAxis)), "Should be dirty");
	process_callback(key::S, key_state::Pressed);

	process_callback(key::D, key_state::Pressed);
	process_callback(key::S, key_state::Released);

	auto actions = get_dirty_actions(player1);

	glm::vec<2, int32_t> movement_inp{};
	for (auto &action_data : actions)
	{
		switch (action_data.action)
		{
		case (state_idx)input_action::YAxis:
		{
			movement_inp.y = action_data.value;
		}
		break;
		case (state_idx)input_action::XAxis:
		{
			movement_inp.x = action_data.value;
		}
		break;
		default:
		{
			LOG("Not implemented");
		}
		break;
		}
	}

	LOG_MEM("Movement inp: ", glm::value_ptr(movement_inp), 2);

	return 0;
}

int new_input_test()
{
	action_owner player1 = get_new_owner();
	action_owner admin = get_new_owner();

	// Key, When it should be marked as changed, State, Effect, initial
	// state
	meta_key forward{
		player1,
		(key_state_t)key_state::Pressed | (key_state_t)key_state::Released,
		(state_idx)input_action::YAxis, action_effect::Positive, key_state::Up};
	meta_key backward{
		player1,
		(key_state_t)key_state::Pressed | (key_state_t)key_state::Released,
		(state_idx)input_action::YAxis, action_effect::Negative, key_state::Up};
	meta_key pause{admin, (key_state_t)key_state::Pressed,
	               (state_idx)input_action::Pause, action_effect::Toggle,
	               key_state::Up};

	bind(key::W, forward);
	bind(key::Up, forward);
	bind(key::S, backward);
	bind(key::ESC, pause);

	// Simulate platform sending key
	process_callback(key::W, key_state::Pressed);
	process_callback(key::S, key_state::Pressed);

	// Consume
	auto actions = get_dirty_actions(player1);
	GOODERT((actions.size() == 1), "Calling W&S should result in one action");
	GOODERT((actions.begin()->action == (state_idx)input_action::YAxis),
	        "Should be the YAxis action");
	GOODERT((actions.begin()->value == 0),
	        "Should be zero as W add 1 and S removes 1");
	handle_input(actions);

	process_callback(key::S, key_state::Pressed);
	process_callback(key::D, key_state::Pressed);
	process_callback(key::ESC, key_state::Pressed);

	actions = get_dirty_actions(player1);
	GOODERT((actions.size() == 0),
	        "S Shouldn't be able to go from pressed to pressed again, D isn't "
	        "bound, Admin is owner of ESC, not player1");
	handle_input(actions);

	actions = get_dirty_actions(admin);
	GOODERT((actions.size() == 1 &&
	         actions.begin()->action == (state_idx)input_action::Pause),
	        "Esc was pressed, owned by admin, it should pause");
	handle_input(actions);

	process_callback(key::W, key_state::Down);

	actions = get_dirty_actions(player1);
	GOODERT((actions.size() == 0),
	        "W key, owned by player, is down, shouldn't be handled as it was "
	        "set to only be marked as dirty when it's Pressed or Released");
	handle_input(actions);

	process_callback(key::W, key_state::Released);

	// actions = get_dirty_actions(player1);
	auto new_actions = get_dirty_actions(player1);
	GOODERT((new_actions.size() == 1 &&
	         new_actions.begin()->action == (state_idx)input_action::YAxis),
	        "W released, owned by player, should be handled");
	GOODERT((new_actions.begin()->value == -1),
	        "Should be -1 as S is still pressed. It's value: "
	            << new_actions.begin()->value);
	handle_input(new_actions);

	process_callback(key::S, key_state::Released);
	actions = get_dirty_actions(player1);
	GOODERT((actions.size() == 1 &&
	         actions.begin()->action == (state_idx)input_action::YAxis),
	        "S released, owned by player, should be handled");
	GOODERT((actions.begin()->value == 0),
	        "Should be 0 as both W & S are released/up");
	handle_input(actions);

	process_callback(key::Up, key_state::Pressed);
	actions = get_dirty_actions(player1);
	GOODERT((actions.size() == 1 &&
	         actions.begin()->action == (state_idx)input_action::YAxis),
	        "Should work with W");
	GOODERT((actions.begin()->value == 1), "1 as if it's W");
	handle_input(actions);

	process_callback(key::W, key_state::Pressed);
	actions = get_dirty_actions(player1);
	GOODERT((actions.size() == 0),
	        "Shouldn't be able to happen as 'Up' is already 'Pressed'");
	handle_input(actions);

	process_callback(key::W, key_state::Released);
	actions = get_dirty_actions(player1);
	GOODERT((actions.size() == 1 &&
	         actions.begin()->action == (state_idx)input_action::YAxis) &&
	            actions.begin()->value == 0,
	        "Should work as 'Up' is 'Pressed'");
	handle_input(actions);

	process_callback(key::Up, key_state::Released);
	actions = get_dirty_actions(player1);
	GOODERT((actions.size() == 0),
	        "Nothing should happens since 'W' already entered 'Release'");
	handle_input(actions);

	return 1;
}

int arena_testing()
{
	LOG("Test main");
	constexpr size_t arena_size = mem::MIN_ARENA_CAPACITY;
	mem::arena transform_b{};
	CHECK(mem::create_arena(arena_size, transform_b),
	      "Failed creating transform arena");

	mem::arena name_b{};
	if (!mem::create_arena(arena_size, name_b))
	{
		LOG("Failed creating nname book arena");
		return -1;
	}
	mem::arena mesh_b{};
	if (!mem::create_arena(arena_size, mesh_b))
	{
		LOG("Failed creating mesh book arena");
		return -1;
	}

	mem::arena transform_a{};
	if (!mem::create_arena(arena_size, transform_a))
	{
		LOG("Failed creating transforms arena");
		return -1;
	}
	mem::arena name_a{};
	if (!mem::create_arena(arena_size, name_a))
	{
		LOG("Failed creating names arena");
		return -1;
	}
	mem::arena mesh_a{};
	if (!mem::create_arena(arena_size, mesh_a))
	{
		LOG("Failed creating mesh arena");
		return -1;
	}

	ecs::storage transform_storage{transform_b, transform_a};
	ecs::storage name_storage{name_b, name_a};
	ecs::storage mesh_storage{mesh_b, mesh_a};

	ecs::entity e1{42};
	ecs::entity e2{0};
	ecs::entity e3{8};

	struct transform
	{
		glm::vec3 pos;
		glm::vec3 scale;
	} *e_transform;

	struct name
	{
		char value[50];
	} *e_name;

	if (!ecs::allocate_component_chill(transform_storage, e1, sizeof(transform),
	                                   (void **)&e_transform))
	{
		return -1;
	}
	new (e_transform) transform{glm::vec3{0}, glm::vec3{1}};
	LOG_MEM("e1 pos: ", e_transform->pos, 3);
	LOG_MEM("e1 scale: ", e_transform->scale, 3);

	if (!ecs::allocate_component_chill(transform_storage, e2, sizeof(transform),
	                                   (void **)&e_transform))
	{
		return -1;
	}
	new (e_transform) transform{glm::vec3{5, 5, 0}, glm::vec3{1}};
	LOG_MEM("e2 pos: ", e_transform->pos, 3);
	LOG_MEM("e2 scale: ", e_transform->scale, 3);

	if (!ecs::allocate_component_chill(name_storage, e1, sizeof(name),
	                                   (void **)&e_name))
	{
		return -1;
	}
	new (e_name) name{"Ooone!!!"};
	LOG_ARR("e1 name: ", e_name->value);

	e_name = ecs::add_raw(name_storage, e2, name{"Twwwwwwwwooo?"});
	LOG_ARR("e2 name: ", e_name->value);

	e_name = ecs::add_raw(name_storage, e3, name{"Thre?"});
	LOG_ARR("e3 name: ", e_name->value);

	auto *mesh_p =
		ecs::add_raw(mesh_storage, e1, renderer::draw_command{36, 1, 0, 0, 0});

	LOG("e1 mesh index count: " << mesh_p->index_count);
	LOG("e1 mesh instance count: " << mesh_p->instance_count);
	LOG("e1 mesh first index: " << mesh_p->first_index);
	LOG("e1 mesh base vetex: " << mesh_p->base_vertex);
	LOG("e1 mesh base instance: " << mesh_p->base_instance);

	for (size_t i{0};
	     i < mem::get_index_of_end(name_storage.components, sizeof(name)); ++i)
	{
		// ecs::entity *e = entities[i];
		// auto *comp_idx = static_cast<decltype(ecs::entity::id) *>(
		// 	mem::get_obj_at(name_b, sizeof(ecs::entity::id), e->id));

		// auto *name_comp = static_cast<name *>(
		// 	mem::get_obj_at(name_a, sizeof(name), *comp_idx));

		const auto *name_comp = reinterpret_cast<name *>(
			name_storage.components.buffer + (i * sizeof(name)));

		LOG("Name: " << name_comp->value);

		// LOG("Entity: " << e->id << " Name: " << name_comp->value);
	}

	// Free arenas
	if (!mem::destroy_arena(transform_b))
	{
		LOG("Failed freeing book arena");
		return -1;
	}

	if (!mem::destroy_arena(name_b))
	{
		LOG("Failed freeing names book arena");
		return -1;
	}

	if (!mem::destroy_arena(mesh_b))
	{
		LOG("Failed freeing mesh book arena");
		return -1;
	}

	if (!mem::destroy_arena(transform_a))
	{
		LOG("Failed freeing transforms arena");
		return -1;
	}

	if (!mem::destroy_arena(name_a))
	{
		LOG("Failed freeing names arena");
		return -1;
	}

	if (!mem::destroy_arena(mesh_a))
	{
		LOG("Failed freeing mesh arena");
		return -1;
	}
	return 1;
}

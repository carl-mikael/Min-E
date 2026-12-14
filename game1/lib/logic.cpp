#include "logic.h"
#include "../src/game1.h"

#include "core/sceneFace.h"
#include "minE.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/matrix.hpp>

namespace
{

void bounce_entities(MinE::engine_state_ *state) noexcept
{
	game1::game_state_ &game_state = m_gs(state);
	++game_state.counter;

	core::scene_ scene;
	core::get_current_scene(state->scenes_state, scene);

	auto comp_it{ecs::comp_begin<glm::mat4>(scene.entities.transform_storage)};

	const auto end_comp_it{
		ecs::comp_end<glm::mat4>(scene.entities.transform_storage)};

	for (; comp_it != end_comp_it; ++comp_it)
	{
		const float move =
			0.025f * sin(static_cast<float>(game_state.counter) * 0.005f);
		glm::vec3 comp_move =
			glm::inverse(comp_it.get()) * glm::vec4{0, move, 0, 0};
		comp_it.get() = glm::translate(comp_it.get(), comp_move);
	}
}

void spin_entities(MinE::engine_state_ *state) noexcept
{
	game1::game_state_ &game_state = m_gs(state);
	++game_state.counter;

	core::scene_ scene;
	core::get_current_scene(state->scenes_state, scene);

	auto comp_it{ecs::comp_begin<glm::mat4>(scene.entities.transform_storage)};

	const auto end_comp_it{
		ecs::comp_end<glm::mat4>(scene.entities.transform_storage)};

	for (; comp_it != end_comp_it; ++comp_it)
	{
		constexpr const float spin_speed = 0.5f;
		const float spin =
			spin_speed * platform::delta_time(state->pf_state.timer);

		comp_it.get() =
			glm::rotate(comp_it.get(), spin, glm::vec3{0.0f, 1.0f, 0.0f});
	}
}

} // namespace

void logic::logic_update(MinE::engine_state_ *state) noexcept
{
	// bounce_entities(state);
	spin_entities(state);
}

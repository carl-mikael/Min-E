#include "eImGui.h"
#include "assetManager.h"
#include "core/sceneFace.h"
#include "macros.h"
#include "minE.h"
#include "platform/platform.h"
#include "renderer/renderer.h"
#include "util/ecs.h"

#include "glm/detail/type_quat.hpp"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/fwd.hpp"
#include "glm/gtc/type_ptr.hpp"
#include <cstdint>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/mat4x4.hpp>
#include <string>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

void editor::imgui_init(platform::window_data *window) noexcept
{
	// Setup Dear ImGui context
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	LOG("Created context");
	ImGuiIO &io = ImGui::GetIO();
	io.ConfigFlags |=
		ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
	io.ConfigFlags |=
		ImGuiConfigFlags_NavEnableGamepad;            // Enable Gamepad Controls
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable; // IF using Docking Branch

	LOG("ImGui init platform/renderer");
	// Setup Platform/Renderer backends
	ImGui_ImplGlfw_InitForOpenGL(
		window->platform_window,
		true); // Second param install_callback=true will install
	           // GLFW callbacks and chain to existing ones.
	LOG("ImGui Impl opengl init");
	ImGui_ImplOpenGL3_Init();
}

void editor::imgui_update_begin(MinE::engine_state_ *state) noexcept
{
	// (Your code calls glfwPollEvents())
	// ...
	// Start the Dear ImGui frame
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();

	ImGui::Begin("Entities");
	core::scene_ scene{};
	core::get_current_scene(state->scenes_state, scene);
	auto transform_it{
		ecs::comp_begin<glm::mat4>(scene.entities.transform_storage)};
	const auto end_comp_it{
		ecs::comp_end<glm::mat4>(scene.entities.transform_storage)};

	auto mesh_it{
		ecs::comp_begin<renderer::draw_command_>(scene.entities.mesh_storage)};

	auto texture_it{ecs::comp_begin<uint32_t>(scene.entities.texture_storage)};

	// scene.entities.
	int i{0};
	for (; transform_it != end_comp_it; ++transform_it, ++mesh_it, ++texture_it)
	{
		ImGui::PushID(++i);
		if (ImGui::CollapsingHeader(("Entity" + std::to_string(i)).c_str()))
		{
#pragma region pos
			glm::vec3 scale{};
			glm::qua<float> rotation{};
			glm::vec3 pos{};
			glm::vec3 skew{};
			glm::vec4 perspective{};
			glm::decompose(transform_it.get(), scale, rotation, pos, skew,
			               perspective);

			ImGui::DragFloat3("Pos", glm::value_ptr(pos), 0.01f);
			transform_it.get() = glm::translate(pos);

			if (ImGui::DragFloat3("Scale", glm::value_ptr(scale), 0.01f))
			{
				// You lose all the information in the matrix if the scale
				// becomes 0. (It would set all values to 0)
				constexpr float min = 0.001f;
				if (scale.x == 0)
				{
					scale.x = min;
				}
				if (scale.y == 0)
				{
					scale.y = min;
				}
				if (scale.z == 0)
				{
					scale.z = min;
				}
			}

			transform_it.get() = glm::scale(transform_it.get(), scale);
#pragma endregion

			// Not updating draw commands right now
			ImGui::DragScalarN("Mesh", ImGuiDataType_U32, &mesh_it.get(), 5);

			const auto last_tex_idx = state->am_state.texture_files.size() - 1;
			ImGui::DragScalar("Texture", ImGuiDataType_U32, &texture_it.get(),
			                  0.05f, 0, &last_tex_idx);
		}

		ImGui::PopID();
	}

	ImGui::End();
}

void editor::imgui_update_end() noexcept
{
	// Rendering
	// (Your code clears your framebuffer, renders your other stuff etc.)
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	// (Your code calls glfwSwapBuffers() etc.)
}

void editor::imgui_terminate() noexcept
{
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
}

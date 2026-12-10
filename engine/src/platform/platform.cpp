#include "platform.h"

#include "../glError.h"
#include "../macros.h"

#include "GLFW/glfw3.h"
#include <cstdint>
#include <glad/glad.h>

namespace
{
struct vec2d
{
	double x_pos;
	double y_pos;
};

constinit vec2d h_mouse_pos{0, 0};
constinit vec2d h_mouse_delta{0, 0};

platform::f_input_callback h_input_callback;
// platform::f_cursor_callback h_cursor_callback;
} // namespace

bool platform::init(int window_width, int window_height, state_ &out_state,
                    f_input_callback input_callback) noexcept
{
	h_input_callback = input_callback;
	// h_cursor_callback = cursor_callback;

	if (!glfwInit())
	{
		LOG("glfwInit not working");
		return false;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, GL_MAJOR_V);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, GL_MINOR_V);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef DEBUG
	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, true);
#endif

	out_state.window.platform_window =
		glfwCreateWindow(window_width, window_height, "MinE", nullptr, nullptr);
	glfwGetWindowSize(out_state.window.platform_window, &out_state.window.width,
	                  &out_state.window.height);

	if (!out_state.window.platform_window)
	{
		glfwTerminate();
		return false;
	}

	glfwMakeContextCurrent(out_state.window.platform_window);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		if (glfwGetCurrentContext() == nullptr)
		{
			LOG("You need to call glfwMakeContextCurrent before trying to load "
			    "function pointers");
		}
		else
		{
			LOG("gladLoadGLLoader couldn't load OpenGL function pointers");
		}
		return false;
	}

#ifdef DEBUG
	// Yoinked from: https://learnopengl.com/In-Practice/Debugging
	int flags;
	glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
	if (flags & GL_CONTEXT_FLAG_DEBUG_BIT)
	{
		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
		glDebugMessageCallback(gl_debug_callback, nullptr);
		glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0,
		                      nullptr, GL_TRUE);
	}
#endif

	if (glfwRawMouseMotionSupported())
	{
		glfwSetInputMode(out_state.window.platform_window,
		                 GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
	}
	else
	{
		LOG("RawMouseMotion isn't supported");
	}

	glfwSetKeyCallback(out_state.window.platform_window,
	                   [](GLFWwindow *, int key, int, int new_state, int)
	                   { h_input_callback(key, new_state); });

	out_state.timer = tick_timer{glfwGetTime(), glfwGetTime()};

	return true;
}

bool platform::update(state_ &pf_state) noexcept
{
	glfwSwapBuffers(pf_state.window.platform_window);
	glfwPollEvents();
	double cursor_xpos{}, cursor_ypos{};
	glfwGetCursorPos(pf_state.window.platform_window, &cursor_xpos,
	                 &cursor_ypos);
	h_mouse_delta = {cursor_xpos - h_mouse_pos.x_pos,
	                 cursor_ypos - h_mouse_pos.y_pos};
	h_mouse_pos = {cursor_xpos, cursor_ypos};

	// h_cursor_callback(cursor_xpos, cursor_ypos);

	double time = glfwGetTime();
	pf_state.timer.last_time = pf_state.timer.tick_time;
	pf_state.timer.tick_time = time;

	if (glfwWindowShouldClose(pf_state.window.platform_window))
	{
		LOG("glfwShouldClose is true, returning false to close");
		return false;
	}

	return true;
}

void platform::qclose(const window_data &window) noexcept
{
	glfwSetWindowShouldClose(window.platform_window, true);
}

void platform::copy_state(state_ *dst, state_ *src) noexcept
{
	// Assuming the same one window all the time. Idk if I can copy the window
	// but I think this is fine
	LOG("Copying pointer to same window");
	dst->window = src->window;
	dst->timer = src->timer;
}

void platform::delete_state(state_ *pf_state) noexcept
{
	pf_state->timer.last_time = 0;
	pf_state->timer.tick_time = 0;
	pf_state->window.height = 0;
	pf_state->window.width = 0;
	// glfwDestroyWindow(pf_state->window.platform_window);
	LOG("Not destroying platform window, using only one window");
}

void platform::terminate() noexcept { glfwTerminate(); }

void platform::set_cursor_mode(platform::window_data window,
                               const cursor_mode new_mode) noexcept
{
	GLenum glfw_cursor_mode{GLFW_CURSOR_NORMAL};

	switch (new_mode)
	{
	case platform::cursor_mode::Normal:
	{
		glfw_cursor_mode = GLFW_CURSOR_NORMAL;
	}
	break;

	case platform::cursor_mode::Hidden:
	{
		glfw_cursor_mode = GLFW_CURSOR_DISABLED;
	}
	break;

	default:
	{
		GOODERT(false, "Using normal cursor mode, case not implemented: "
		                   << (int32_t)new_mode);
	}
	break;
	}

	glfwSetInputMode(window.platform_window, GLFW_CURSOR, glfw_cursor_mode);
}

platform::cursor_mode
platform::get_cursor_mode(platform::window_data window) noexcept
{
	platform::cursor_mode mode{cursor_mode::Normal};

	const int glfw_cursor_mode =
		glfwGetInputMode(window.platform_window, GLFW_CURSOR);

	switch (glfw_cursor_mode)
	{

	case GLFW_CURSOR_NORMAL:
	{
		mode = platform::cursor_mode::Normal;
	}
	break;

	case GLFW_CURSOR_DISABLED:
	{
		mode = platform::cursor_mode::Hidden;
	}
	break;

	default:
	{
		GOODERT(false, "Cursor mode case not implemented: "
		                   << (int32_t)glfw_cursor_mode);
	}
	break;
	}

	return mode;
}

void platform::get_cursor_pos(platform::window_data window, double &x_pos,
                              double &y_pos) noexcept
{
	glfwGetCursorPos(window.platform_window, &x_pos, &y_pos);
}

void platform::set_cursor_pos(platform::window_data window, const double x_pos,
                              const double y_pos) noexcept
{
	glfwSetCursorPos(window.platform_window, x_pos, y_pos);
}

// void platform::get_mouse_delta(double dx, double dy) noexcept
// {
//     h_mouse_delta = {}
// }

void platform::get_mouse_delta(double &out_dx, double &out_dy) noexcept
{
	out_dx = h_mouse_delta.x_pos;
	out_dy = h_mouse_delta.y_pos;
}

void platform::set_time(const double in_time) noexcept { glfwSetTime(in_time); }

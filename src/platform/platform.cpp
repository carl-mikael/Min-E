#include "platform.h"

#include "../glError.h"
#include "../macros.h"

#include "GLFW/glfw3.h"
#include <cstdint>
#include <glad/glad.h>

#ifdef EDITOR
#include "../editor/editor.h"
#endif

namespace
{
platform::input_callback inp_callback;
}

bool platform::init(int window_width, int window_height,
                    window_data &out_window,
                    input_callback key_callback) noexcept
{
	inp_callback = key_callback;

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

	out_window.platform_window =
		glfwCreateWindow(window_width, window_height, "MinE", nullptr, nullptr);
	glfwGetWindowSize(out_window.platform_window, &out_window.width,
	                  &out_window.height);

	if (!out_window.platform_window)
	{
		glfwTerminate();
		return false;
	}

	glfwMakeContextCurrent(out_window.platform_window);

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
		glfwSetInputMode(out_window.platform_window, GLFW_RAW_MOUSE_MOTION,
		                 GLFW_TRUE);
	}
	else
	{
		LOG("RawMouseMotion isn't supported");
	}

	glfwSetKeyCallback(out_window.platform_window,
	                   [](GLFWwindow *, int key, int, int new_state, int)
	                   { inp_callback(key, new_state); });

#ifdef EDITOR
	editor::init(out_window);
#endif

	return true;
}

bool platform::update(const platform::window_data &window,
                      platform::tick_timer &timer) noexcept
{
#ifdef EDITOR
	// update_end before update_begin because it's a looping.
	// End should be after your rendering and before swapping buffers.
	editor::update_end();
#endif

	glfwSwapBuffers(window.platform_window);
	glfwPollEvents();

	double time = glfwGetTime();
	timer.last_time = timer.tick_time;
	timer.tick_time = time;

#ifdef EDITOR
	// Should be after events are pulled
	editor::update_begin();
#endif

	if (glfwWindowShouldClose(window.platform_window))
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

void platform::terminate() noexcept
{
#ifdef EDITOR
	editor::terminate();
#endif
	glfwTerminate();
}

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

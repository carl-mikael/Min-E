#pragma once

#include <cstdint>
struct GLFWwindow;

namespace platform
{
enum class cursor_mode : uint8_t
{
	None,
	Normal,
	Hidden,
};

struct window_data
{
	int width, height;
	GLFWwindow *platform_window;
};

struct tick_timer
{
	double tick_time;
	double last_time;
};

struct state_
{
	window_data window;
	tick_timer timer;
};

using f_input_callback = void (*)(int32_t key, int32_t new_state);
// using f_cursor_callback = void (*)(double x_pos, double y_pos);

bool init(int width, int height, state_ &out_state,
          f_input_callback input_callback) noexcept;

inline constexpr float get_aspect(const window_data &window,
                                  const bool is_two_players) noexcept
{
	return (static_cast<float>(window.width) / (is_two_players ? 2 : 1)) /
	       static_cast<float>(window.height);
}

bool update(state_ &pf_state) noexcept;

// Close at next update
void qclose(const window_data &window) noexcept;

void copy_state(state_ *dst, state_ *src) noexcept;

void delete_state(state_ *pf_state) noexcept;

void terminate() noexcept;

void set_cursor_mode(platform::window_data window,
                     const cursor_mode new_mode) noexcept;

[[nodiscard]]
platform::cursor_mode get_cursor_mode(platform::window_data window) noexcept;

void get_cursor_pos(platform::window_data window, double &x_pos,
                    double &y_pos) noexcept;

void set_cursor_pos(platform::window_data window, const double x_pos,
                    const double y_pos) noexcept;

void get_cursor_delta(double &out_dx, double &out_dy) noexcept;

void set_time(const double in_time) noexcept;

inline double delta_time(const tick_timer &timer) noexcept
{
	return timer.tick_time - timer.last_time;
}

} // namespace platform

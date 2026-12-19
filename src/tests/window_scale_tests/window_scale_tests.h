#pragma once

#include "tests/suite/suite.h"
#include "os/window/window/window.h"

namespace tests {

	struct window_scale_seen {

		int32_t changes = 0;
		uint32_t dpi = 0;
		float scale = 0.0f;
		int32_t width = 0;
		int32_t height = 0;
		int32_t mouse_x = -1;
		int32_t mouse_y = -1;

	};

	window_scale_seen window_scale_events ( const os::window* on );

	void wayland_window_draws_sharp_at_fractional_scales ( check& report );

	void wayland_window_uses_whole_buffer_scales_without_fractions ( check& report );

	void window_scale_tests ( suite& into );

}
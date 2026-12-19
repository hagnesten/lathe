#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"

#define WINDOW_ICON_TESTS_BIG 32
#define WINDOW_ICON_TESTS_SMALL 16
#define WINDOW_ICON_TESTS_SEE_THROUGH 0x80FF0000u
#define WINDOW_ICON_TESTS_PREMULTIPLIED 0x80800000u

namespace tests {

	void window_icon_pixels ( stock::list < uint32_t >& out, int32_t size, uint32_t seed );

	void wayland_window_shows_its_icon ( check& report );

	void wayland_window_without_icons_says_so ( check& report );

	void x11_window_carries_its_icon ( check& report );

	void window_icon_tests ( suite& into );

}
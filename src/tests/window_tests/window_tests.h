#pragma once

#include "tests/suite/suite.h"
#include "os/window/window/window.h"
#include "os/window/window_events/window_events.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define WINDOW_TESTS_ROUNDS 60

namespace tests {

	bool window_able ( check& report );

	os::window_options window_quiet ( int32_t width, int32_t height );

	int32_t window_drain ( os::event_kind kind, const os::window* from );

	void window_opens_hidden_with_its_size_title_and_handle ( check& report );

	void window_moves_and_resizes_with_events ( check& report );

	void windows_get_their_own_events ( check& report );

	void window_shown_without_activation_never_takes_focus ( check& report );

	void window_translates_maximize_restore_and_dpi_changes ( check& report );

	void monitors_list_the_primary_first_with_work_areas ( check& report );

	void window_goes_fullscreen_on_a_monitor_and_back ( check& report );

	void window_closed_with_events_waiting_drops_them ( check& report );

	void presented_pictures_arrive_whole_by_every_route ( check& report );

	void a_window_takes_frames_of_changing_size ( check& report );

	bool window_null_able ( check& report, stock::text& folder );

	void window_null_done ( check& report, const stock::text& folder );

	os::window* window_null_open ( const char* title, bool own_frame );

	void window_null_events ( stock::list < os::event >& out, stock::list < stock::text >& texts );

	void wayland_window_shows_frames_and_follows_the_compositor ( check& report );

	void wayland_keyboard_types_through_the_compositor_keymap ( check& report );

	void wayland_pointer_moves_presses_and_scrolls ( check& report );

	void wayland_fingers_and_pens_touch ( check& report );

	void wayland_holds_the_pointer_and_tells_how_far_it_moves ( check& report );

	void x11_tells_how_far_the_mouse_moves ( check& report );

	void window_tests_hold_on_wayland_too ( check& report );

	void windows_open_every_time_the_last_one_closed ( check& report );

	void window_tests ( suite& into );

}
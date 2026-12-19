#pragma once

#include "tests/suite/suite.h"
#include "os/window/window/window.h"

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

	void window_tests ( suite& into );

}
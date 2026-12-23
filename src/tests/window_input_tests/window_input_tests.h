#pragma once

#include "tests/suite/suite.h"
#include "tests/typing_tests/typing_tests.h"
#include "os/window/window/window.h"

#define WINDOW_INPUT_TESTS_FORCE_POSITION 0x0020u
#define WINDOW_INPUT_TESTS_EXCLUDE 0x0080u

namespace tests {

	int32_t window_input_collect ( const os::window* from, stock::list < os::event >& out );

	int32_t window_input_count ( const stock::list < os::event >& events, os::event_kind kind );

	const os::event* window_input_find ( const stock::list < os::event >& events, os::event_kind kind );

	void keys_map_scan_codes_both_ways ( check& report );

	void key_messages_become_key_events_with_repeats ( check& report );

	void held_modifiers_ride_on_later_events ( check& report );

	void text_messages_join_surrogates_and_drop_controls ( check& report );

	void typed_characters_carry_their_letters ( check& report );

	void clipboard_text_turns_line_ends_both_ways ( check& report );

	void mouse_messages_become_mouse_events ( check& report );

	void a_finger_and_a_pen_touch_and_lead_the_mouse ( check& report );

#if defined ( _WIN32 )

	void windows_pointers_are_read_as_fingers_and_pens ( check& report );

#endif

	void losing_focus_releases_held_keys ( check& report );

	void cursors_are_made_from_pixels_and_chosen_per_window ( check& report );

	typing_seen window_input_typing ( const os::window* on );

	void windows_input_method_composes_and_commits_through_imm ( check& report );

	void presses_keep_the_moment_they_were_heard ( check& report );

	void system_times_become_clock_times ( check& report );

	void window_input_tests ( suite& into );

}
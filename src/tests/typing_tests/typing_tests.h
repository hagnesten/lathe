#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/window/window.h"
#include "os/window/window_events/window_events.h"
#include "os/window/window_peer/window_peer.h"

#define TYPING_TESTS_WAIT 2000000000ll
#define TYPING_TESTS_KEYCODE 230

namespace tests {

	struct typing_seen {

		stock::text typed;
		int32_t downs = 0;
		int32_t started = 0;
		int32_t updated = 0;
		int32_t committed = 0;
		int32_t ended = 0;
		stock::text preedit;
		int32_t caret = -1;
		stock::text commit;

	};

	stock::text typing_compose ( const uint32_t* keysyms, int32_t count );

	void typing_take ( const os::event& one, typing_seen& seen );

	typing_seen typing_events ( const os::window* on, bool settle );

	void typing_press ( const os::window* on, os::key which );

	typing_seen typing_x11 ( os::window_peer& peer, const os::window* on, const uint32_t* presses, int32_t count, int32_t wanted );

	void compose_builds_accented_letters_from_dead_keys_and_the_compose_key ( check& report );

	void wayland_dead_keys_and_the_compose_key_type_accented_letters ( check& report );

	void wayland_input_method_shows_and_commits_text ( check& report );

	void x11_dead_keys_and_the_compose_key_type_accented_letters ( check& report );

	void typing_tests ( suite& into );

}
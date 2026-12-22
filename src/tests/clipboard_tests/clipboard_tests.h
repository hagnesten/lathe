#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/containers/list/list.h"
#include "os/window/window/window.h"
#include "os/window/private_desk/private_desk.h"
#include "os/window/desk_peer/desk_peer.h"

#define CLIPBOARD_TESTS_LONG 600000
#define CLIPBOARD_TESTS_WAIT 2000000000ll
#define CLIPBOARD_TESTS_WINDOW 0x400001u
#define CLIPBOARD_TESTS_PROPERTY 77u
#define CLIPBOARD_TESTS_SEQUENCE 9u

namespace tests {

	void wayland_clipboard_copies_and_pastes_with_other_programs ( check& report );

	void clipboard_long_text ( stock::text& out, int32_t size );

	void x11_clipboard_copies_and_pastes_with_other_programs ( check& report );

	void x11_clipboard_waits_for_slow_programs ( check& report );

	void wayland_primary_selection_is_shared_with_other_programs ( check& report );

	void x11_primary_selection_is_shared_with_other_programs ( check& report );

	void x11_events_behind_a_reply_are_heard_at_once ( check& report );

	void clipboard_narrow_text_follows_its_code_page ( check& report );

	void windows_clipboard_copies_and_pastes_in_the_service_window_station ( check& report );

	void clipboard_inside ( check& report, const os::private_desk& desk, stock::writer& said );

	int32_t clipboard_changes ( const os::window* on );

	int32_t clipboard_changes_wait ( const os::window* on );

	bool clipboard_units_are ( const stock::list < uint16_t >& units, const stock::text& words );

	bool clipboard_second_paste ( const os::private_desk& desk, os::desk_pasted& out, stock::writer& said );

	bool clipboard_second_copy ( const os::private_desk& desk, const char* kind, const stock::text& words, const char* extra, stock::writer& said );

	void clipboard_tests ( suite& into );

}
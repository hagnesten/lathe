#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"

#define CLIPBOARD_TESTS_LONG 600000

namespace tests {

	void wayland_clipboard_copies_and_pastes_with_other_programs ( check& report );

	void clipboard_long_text ( stock::text& out, int32_t size );

	void x11_clipboard_copies_and_pastes_with_other_programs ( check& report );

	void wayland_primary_selection_is_shared_with_other_programs ( check& report );

	void x11_primary_selection_is_shared_with_other_programs ( check& report );

	void clipboard_tests ( suite& into );

}
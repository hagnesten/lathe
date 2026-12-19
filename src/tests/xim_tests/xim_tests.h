#pragma once

#include "tests/suite/suite.h"
#include "tests/typing_tests/typing_tests.h"
#include "os/window/window/window.h"

#define XIM_TESTS_WAIT 3000000000ll
#define XIM_TESTS_PASS 38

namespace tests {

	int32_t xim_wait ( const os::window* on, typing_seen& seen, int32_t wanted );

	bool xim_decoded ( const char* bytes, int32_t size, const char* wanted );

	void compound_text_decodes_the_charsets_x_uses ( check& report );

	void xim_run ( check& report, bool utf8, bool through_property );

	void x11_input_method_composes_and_commits_utf8_through_xim ( check& report );

	void x11_input_method_composes_and_commits_compound_text_through_xim ( check& report );

	void xim_tests ( suite& into );

}
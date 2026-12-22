#pragma once

#include "tests/suite/suite.h"
#include "code/compile/link/coff/coff.h"

namespace tests {

	struct noted_row {

		int64_t at = 0;
		int64_t line = 0;
		int64_t column = 0;

	};

	bool linux_note_compile ( const char* letters, bool debug, bool optimize, code::coff_object& out, check& report );

	const code::coff_section* linux_note_find ( const code::coff_object& from, const char* name );

	int64_t linux_note_number ( const uint8_t*& at, bool negatives );

	void linux_note_rows ( const code::coff_section& lines, stock::list < noted_row >& rows );

	void linux_notes_map_code_to_lines ( check& report );

	void linux_notes_leave_the_code_alone ( check& report );

	void linux_notes_survive_damage ( check& report );

	void linux_notes_lead_a_debugger ( check& report );

	void linux_note_tests ( suite& into );

}
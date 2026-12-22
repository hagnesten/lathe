#pragma once

#include "tests/suite/suite.h"
#include "workshop/coloring/coloring.h"

namespace tests {

	struct coloring_mark {

		int32_t line = -1;
		int32_t column = 0;
		workshop::code_tone tone = workshop::code_tone::PLAIN;

	};

	struct coloring_row {

		const char* what = nullptr;
		coloring_mark marks [ 8 ];

	};

	workshop::code_tone writing_tone_at ( const workshop::code_line& line, int32_t column );

	void writing_edits_and_undoes ( check& report );

	void writing_indents_comments_and_saves ( check& report );

	void writing_enter_indents_by_brackets ( check& report );

	void coloring_expects ( check& report, const stock::list < workshop::code_line >& out, const coloring_row* rows, int32_t count );

	void coloring_marks_code ( check& report );

	void suggesting_completes_names ( check& report );

	void writing_tests ( suite& into );

}
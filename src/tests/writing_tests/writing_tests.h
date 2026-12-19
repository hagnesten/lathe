#pragma once

#include "tests/suite/suite.h"
#include "workshop/coloring/coloring.h"

namespace tests {

	workshop::code_tone writing_tone_at ( const workshop::code_line& line, int32_t column );

	void writing_edits_and_undoes ( check& report );

	void writing_indents_comments_and_saves ( check& report );

	void writing_enter_indents_by_brackets ( check& report );

	void coloring_marks_code ( check& report );

	void suggesting_completes_names ( check& report );

	void writing_tests ( suite& into );

}
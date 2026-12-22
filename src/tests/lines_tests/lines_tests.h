#pragma once

#include "tests/suite/suite.h"

namespace tests {

	bool lines_reads ( const char* letters );

	void lines_read_words_numbers_text_and_references ( check& report );

	void lines_refuse_broken_lines ( check& report );

	void lines_write_and_read_back ( check& report );

	void lines_survive_damaged_input ( check& report );

	void lines_know_a_file_by_its_first_line ( check& report );

	void lines_tests ( suite& into );

}
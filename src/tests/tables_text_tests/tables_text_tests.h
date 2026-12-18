#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void csv_reads_fields_quotes_and_line_ends ( check& report );

	void csv_refuses_broken_quotes ( check& report );

	void csv_writes_and_reads_back ( check& report );

	void ini_reads_sections_keys_and_comments ( check& report );

	void ini_refuses_broken_lines ( check& report );

	void ini_writes_and_reads_back ( check& report );

	void tables_text_survive_damaged_input ( check& report );

	void tables_text_tests ( suite& into );

}
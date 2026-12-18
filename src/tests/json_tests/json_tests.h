#pragma once

#include "tests/suite/suite.h"
#include "stock/formats/json/json.h"

namespace tests {

	bool json_reads ( const char* letters, const stock::json_options& options = stock::json_options ( ) );

	void json_reads_every_kind_of_value ( check& report );

	void json_accepts_what_the_standard_allows ( check& report );

	void json_refuses_what_the_standard_refuses ( check& report );

	void json_options_allow_comments_and_trailing_commas ( check& report );

	void json_writes_and_reads_back ( check& report );

	void json_reports_where_it_failed ( check& report );

	void json_survives_damaged_input ( check& report );

	void json_tests ( suite& into );

}
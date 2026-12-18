#pragma once

#include "tests/suite/suite.h"

namespace tests {

	bool xml_reads ( const char* letters );

	void xml_reads_elements_attributes_and_text ( check& report );

	void xml_refuses_what_is_not_well_formed ( check& report );

	void xml_writes_and_reads_back ( check& report );

	void xml_reports_where_it_failed ( check& report );

	void xml_survives_damaged_input ( check& report );

	void xml_tests ( suite& into );

}
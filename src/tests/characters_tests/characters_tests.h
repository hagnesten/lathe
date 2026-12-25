#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/writer/writer.h"

#define CHARACTERS_TEST_FOLDER "LATHE_CHARACTERS"
#define CHARACTERS_TEST_POINTS 256

namespace tests {

	struct characters_case {

		uint32_t codes [ CHARACTERS_TEST_POINTS ] = { };
		bool split [ CHARACTERS_TEST_POINTS + 1 ] = { };
		int32_t count = 0;

	};

	bool characters_open ( check& report, const char* name, stock::list < uint8_t >& out );

	bool characters_line ( const stock::list < uint8_t >& from, int32_t& at, characters_case& out );

	void characters_know_their_kind ( check& report );

	void characters_join_into_what_is_seen ( check& report );

	void characters_step_both_ways ( check& report );

	void characters_join_as_the_standard_says ( check& report );

	void characters_marks ( const char* letters, stock::writer& out );

	void characters_wrap_where_a_line_may_end ( check& report );

	void characters_wrap_as_the_standard_says ( check& report );

	void characters_change_case ( check& report );

	void characters_tests ( suite& into );

}
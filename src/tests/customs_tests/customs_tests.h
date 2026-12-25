#pragma once

#include "stock/strings/text/text.h"
#include "tests/suite/suite.h"
#include "sdk/lathe/lathe.h"

#define CUSTOMS_AFTERNOON 1767193440ll

namespace tests {

	struct customs_case {

		const char* code = "";
		const char* pattern = "";
		double value = 0.0;
		const char* wanted = "";

	};

	stock::text customs_filled ( const char* code, const char* pattern, lathe::ui_argument given );

	void customs_numbers_follow_their_language ( check& report );

	void customs_dates_follow_their_language ( check& report );

	void customs_places_are_read_safely ( check& report );

	void customs_rows_are_whole ( check& report );

	void customs_reach_a_game_text ( check& report );

	void customs_tests ( suite& into );

}
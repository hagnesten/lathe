#pragma once

#include "tests/suite/suite.h"

#define COLLATING_CASE_WORDS 4

namespace tests {

	struct collating_case {

		const char* language = "";
		const char* words [ COLLATING_CASE_WORDS ] = { };

	};

	struct lettering_case {

		const char* language = "";
		bool upper = false;
		const char* words = "";
		const char* wanted = "";

	};

	void collating_orders_as_the_standard_says ( check& report );

	void collating_orders_everyday_words ( check& report );

	void collating_follows_the_language ( check& report );

	void collating_capitals_follow_the_language ( check& report );

	void collating_orders_the_same_both_ways ( check& report );

	void collating_tests ( suite& into );

}
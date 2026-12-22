#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/names/names.h"
#include "os/threading/threads/threads.h"

#define NAMES_TEST_COUNT 6000
#define NAMES_TEST_THREADS 4

namespace tests {

	struct names_race {

		stock::name made [ NAMES_TEST_COUNT ];

	};

	void names_words ( int32_t number, char* out );

	void names_run ( void* given );

	void names_are_one_for_the_same_words ( check& report );

	void names_agree_between_threads ( check& report );

	void names_tests ( suite& into );

}
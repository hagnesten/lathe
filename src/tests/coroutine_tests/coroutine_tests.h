#pragma once

#include "tests/suite/suite.h"

namespace tests {

	extern const char coroutines_head [ ];

	void coroutines_run ( const char* letters, const char* wanted, const char* clause, check& report );

	void coroutines_yield_values_in_order ( check& report );

	void coroutines_wait_for_each_other ( check& report );

	void coroutines_keep_locals_between_waits ( check& report );

	void coroutines_destroy_what_they_hold ( check& report );

	void coroutines_choose_how_a_value_is_awaited ( check& report );

	void coroutines_build_the_promise_from_parameters ( check& report );

	void coroutines_take_memory_from_the_promise ( check& report );

	void coroutines_align_what_they_keep ( check& report );

	void coroutines_give_exceptions_to_the_promise ( check& report );

	void coroutines_are_refused_with_reasons ( check& report );

	void coroutine_tests ( suite& into );

}
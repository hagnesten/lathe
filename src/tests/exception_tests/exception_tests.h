#pragma once

#include "tests/suite/suite.h"

#define EXCEPTION_RUNTIME 15
#define EXCEPTION_ROOM 2000

namespace tests {

	extern const char exceptions_head [ ];

	void exceptions_run ( const char* letters, const char* wanted, const char* clause, check& report );

	void exceptions_check ( const char* letters, const char* wanted, int32_t level, const char* clause, check& report );

	void exceptions_reach_the_right_handler ( check& report );

	void exceptions_destroy_what_was_built ( check& report );

	void exceptions_give_memory_back ( check& report );

	void exceptions_may_be_thrown_again ( check& report );

	void exceptions_leave_handlers_by_every_way ( check& report );

	void exceptions_reach_handlers_of_whole_functions ( check& report );

	void exceptions_start_statics_again ( check& report );

	void exceptions_keep_registers_and_stack ( check& report );

	void exceptions_stop_at_noexcept ( check& report );

	void exceptions_report_failed_casts ( check& report );

	void exceptions_name_what_may_throw ( check& report );

	void exceptions_are_refused_with_reasons ( check& report );

	void exception_tests ( suite& into );

}
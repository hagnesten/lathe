#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void windows_uuids_become_shared_constants ( check& report );

	void windows_short_pointers_take_four_bytes ( check& report );

	void windows_arrays_without_a_size_end_a_class ( check& report );

	void windows_names_decide_what_is_compiled ( check& report );

	void windows_declarations_take_every_form ( check& report );

	void windows_pragmas_expand_their_macros ( check& report );

	void operators_take_the_address_of_a_class ( check& report );

	void windows_run ( const char* letters, const char* option, uint32_t wanted, const char* clause, check& report );

	void windows_h_program_runs ( check& report );

	void windows_longjmp_lands_where_setjmp_was ( check& report );

	void windows_code_tests ( suite& into );

}
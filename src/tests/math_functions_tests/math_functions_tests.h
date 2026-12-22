#pragma once

#include "tests/suite/suite.h"
#include "tests/math_references/circular/circular.h"
#include "tests/math_references/growth/growth.h"
#include "tests/math_references/hyperbolic/hyperbolic.h"
#include "tests/math_references/roots/roots.h"

#define MATH_FUNCTIONS_BOUND 1.0
#define MATH_FUNCTIONS_SWEEP 20000

namespace tests {

	typedef double ( *math_function ) ( double input, double other );

	typedef float ( *math_function_float ) ( float input, float other );

	double math_ulps ( double got, double expected, double expected_low );

	double math_worst ( const math_reference* cases, int32_t count, math_function run );

	bool math_within ( check& report, const math_reference* cases, int32_t count, math_function run, const char* what );

	bool math_same_bits ( double got, double wanted );

	bool math_same_bits_float ( float got, float wanted );

	uint64_t math_sweep_hash ( math_function run, math_function_float run_float, int32_t least_exponent, int32_t most_exponent, bool two );

	void trigonometry_is_within_one_ulp ( check& report );

	void exponentials_are_within_one_ulp ( check& report );

	void logarithms_are_within_one_ulp ( check& report );

	void powers_and_roots_are_within_one_ulp ( check& report );

	void hyperbolics_are_within_one_ulp ( check& report );

	void inverse_trigonometry_is_within_one_ulp ( check& report );

	void trigonometry_handles_special_values ( check& report );

	void exponentials_and_logarithms_handle_special_values ( check& report );

	void powers_follow_every_c99_special_case ( check& report );

	void roots_and_hyperbolics_handle_special_values ( check& report );

	void inverse_trigonometry_handles_special_values ( check& report );

	void atan2_follows_every_c99_special_case ( check& report );

	void functions_keep_their_symmetries ( check& report );

	void functions_agree_with_their_identities ( check& report );

	void exact_results_come_out_exact ( check& report );

	void float_functions_round_the_double_results ( check& report );

	void function_outputs_match_their_golden_hashes ( check& report );

	void math_functions_tests ( suite& into );

}
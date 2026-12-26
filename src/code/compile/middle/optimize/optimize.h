#pragma once

#include "code/compile/middle/ir/ir.h"

#define OPTIMIZE_MOST_ROUNDS 8

namespace code {

	void optimize_function ( ir_function& into );

	bool optimize_fold ( ir_function& into );

	int32_t optimize_truth ( const ir_function& from, const ir_instruction& one );

	bool optimize_narrow ( ir_function& into, int32_t value );

	bool optimize_fold_one ( ir_function& into, int32_t value, int32_t& replacement );

	bool optimize_must_stay ( const ir_function& from, const ir_instruction& one );

	bool optimize_dead ( ir_function& into );

	void optimize_known ( ir_function& into, int32_t block, int32_t target, int32_t condition, bool truth );

	bool optimize_shorten ( ir_function& into, int32_t block, const stock::list < int32_t >& uses );

	bool optimize_ways ( ir_function& into );

	bool optimize_branches ( ir_function& into );

	bool optimize_constant ( const ir_function& from, int32_t value, int64_t& number );

	int32_t optimize_make_constant ( ir_function& into, ir_type type, int64_t number );

	int64_t optimize_high ( bool is_signed, int64_t left, int64_t right );

	bool optimize_count ( ir_op op, ir_type type, int64_t given, int64_t& result );

	int64_t optimize_wrap ( ir_type type, int64_t number );

	double optimize_real_made ( ir_op op, double a, double b );

	double optimize_real ( ir_type type, int64_t bits );

	int64_t optimize_bits ( ir_type type, double value );

}
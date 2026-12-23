#pragma once

#include "code/compile/front/unit/unit.h"

#define COMPLEX_SPACE "__lathe_complex"

namespace code {

	struct complex_sides {

		operand real;
		operand imaginary;
		bool pair = false;

	};

	extern const char complex_text [ ];

	int32_t complex_type ( translation& t, int32_t part, int32_t place );

	int32_t complex_part ( const translation& t, int32_t type );

	bool complex_counts ( const translation& t, int32_t type );

	bool complex_literal ( const piece& literal, stock::text& plain );

	bool complex_suffix ( char letter );

	void complex_opening ( translation& t );

	operand complex_made ( translation& t, int32_t part, const operand& real, const operand& imaginary, int32_t place );

	operand complex_side ( translation& t, const operand& value, bool imaginary, int32_t place );

	complex_sides complex_split ( translation& t, const operand& value, int32_t part, int32_t place );

	operand complex_convert ( translation& t, const operand& from, int32_t to, int32_t place, bool cast );

	int32_t complex_rank ( translation& t, int32_t from, int32_t to );

	int32_t complex_shared ( translation& t, int32_t a, int32_t b, int32_t place );

	void complex_call ( translation& t, bool divides, int32_t part, const complex_sides& a, const complex_sides& b, int32_t address );

	operand complex_multiply ( translation& t, int32_t part, const complex_sides& a, const complex_sides& b, int32_t place );

	operand complex_divide ( translation& t, int32_t part, const complex_sides& a, const complex_sides& b, int32_t place );

	operand complex_arithmetic ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	operand complex_compare ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	operand complex_unary ( translation& t, uint32_t mark, const operand& value, int32_t place );

	operand complex_named_side ( translation& t );

	operand complex_pair ( translation& t, int32_t place );

}
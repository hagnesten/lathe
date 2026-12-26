#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

#define VECTORS_BYTES 16
#define VECTORS_HALF 8
#define VECTORS_MOST_LANES 16
#define VECTORS_EQUAL_LONGS ( IR_LANES_66 | IR_LANES_BOTH | 0x76 )
#define VECTORS_FLIP ( IR_LANES_66 | IR_LANES_BOTH | 0xEF )
#define VECTORS_ORDER_FLOATS ( IR_LANES_BOTH | IR_LANES_BYTE | 0xC2 )
#define VECTORS_FLOATS_FROM_INTEGERS 0x5B
#define VECTORS_INTEGERS_FROM_FLOATS ( IR_LANES_F3 | 0x5B )
#define VECTORS_ROOT 0x51

namespace code {

	struct vector_step {

		int32_t form = 0;
		int32_t byte = 0;
		bool swapped = false;
		bool inverted = false;

	};

	int32_t vectors_of ( translation& t, int32_t element, int32_t bytes, int32_t place );

	int32_t vectors_aligned ( translation& t, int32_t type, int32_t align );

	int32_t vectors_plain ( translation& t, int32_t type );

	int32_t vectors_mask ( translation& t, int32_t type );

	bool vectors_is ( const translation& t, int32_t type );

	bool vectors_match ( translation& t, int32_t from, int32_t to, bool cast );

	bool vectors_as_whole ( translation& t, int32_t from, int32_t to );

	operand vectors_retyped ( translation& t, const operand& value, int32_t type );

	int32_t vectors_widened ( translation& t, const operand& value );

	int32_t vectors_narrowed ( translation& t, int32_t type, int32_t value );

	int32_t vectors_prefix ( const translation& t, int32_t element );

	int32_t vectors_ones ( translation& t );

	vector_step vectors_arithmetic_step ( const translation& t, uint32_t mark, int32_t element );

	vector_step vectors_order_step ( const translation& t, uint32_t mark, int32_t element );

	operand vectors_made ( int32_t type, int32_t value );

	operand vectors_lane ( translation& t, const operand& from, int32_t lane );

	operand vectors_spread ( translation& t, const operand& value, int32_t type, int32_t place );

	operand vectors_by_lane ( translation& t, uint32_t mark, const operand& left, const operand& right, bool compare, int32_t place );

	operand vectors_binary ( translation& t, uint32_t mark, const operand& left, const operand& right, bool compare, int32_t place );

	operand vectors_unary ( translation& t, uint32_t mark, const operand& value, int32_t place );

	operand vectors_index ( translation& t, const operand& vector, const operand& index, int32_t place );

	operand vectors_supplied ( translation& t, supplied_kind kind, int32_t place );

	operand vectors_shuffle ( translation& t, int32_t place );

	int32_t vectors_shuffled ( translation& t, const operand& a, const operand& b, const int64_t* lanes );

	operand vectors_convert ( translation& t, const operand& value, int32_t type );

}
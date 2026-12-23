#pragma once

#include "code/compile/front/unit/unit.h"

#define LANES_COUNT 319
#define LANES_GIVEN -1
#define LANES_MOST_SHIFT 255
#define LANES_FUSED_SINGLE 0x71
#define LANES_FUSED_DOUBLE 0xF1
#define LANES_SHIFT( group ) ( IR_LANES_66 | IR_LANES_BOTH | IR_LANES_GROUP | IR_LANES_BYTE | ( group ) << IR_LANES_GROUP_AT )
#define LANES_MOVE_LOW_FLOAT ( IR_LANES_F3 | IR_LANES_BOTH | 0x10 )
#define LANES_MOVE_LOW_DOUBLE ( IR_LANES_F2 | IR_LANES_BOTH | 0x10 )
#define LANES_WIDEN_DOUBLE ( IR_LANES_F3 | 0x7E )
#define LANES_FROM_INTEGER ( IR_LANES_66 | 0x6E )
#define LANES_SHUFFLE_FLOATS ( IR_LANES_BOTH | IR_LANES_BYTE | 0xC6 )
#define LANES_SHUFFLE_DOUBLES ( IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC6 )
#define LANES_SHUFFLE_INTEGERS ( IR_LANES_66 | IR_LANES_BYTE | 0x70 )
#define LANES_JOIN_LOW_DOUBLES ( IR_LANES_66 | IR_LANES_BOTH | 0x14 )
#define LANES_JOIN_HIGH_DOUBLES ( IR_LANES_66 | IR_LANES_BOTH | 0x15 )
#define LANES_JOIN_LOW_BYTES ( IR_LANES_66 | IR_LANES_BOTH | 0x60 )
#define LANES_JOIN_LOW_SHORTS ( IR_LANES_66 | IR_LANES_BOTH | 0x61 )
#define LANES_JOIN_LOW_LONGS ( IR_LANES_66 | IR_LANES_BOTH | 0x6C )

namespace code {

	enum class lanes_way : uint8_t {

		MADE,
		SWAPPED,
		SWAPPED_LOW,
		WITH_ITSELF,
		COMPARED,
		KEPT,
		ZERO,
		WIDENED,
		SPREAD,
		LISTED,
		LISTED_BACK,
		LOADED,
		LOADED_LOW,
		LOADED_INTO,
		STORED,
		STORED_LOW,
		SHIFTED,
		FUSED,
		FENCED,
		SKIPPED

	};

	struct lanes_function {

		const char* name = "";
		lanes_way way = lanes_way::MADE;
		int32_t form = 0;
		int32_t byte = 0;
		ir_type part = ir_type::NONE;

	};

	extern const lanes_function lanes_functions [ LANES_COUNT ];

	const lanes_function* lanes_named ( const translation& t, int32_t function_index );

	int32_t lanes_make ( translation& t, ir_type type, int32_t form, int32_t byte, int32_t a, int32_t b );

	int32_t lanes_again ( translation& t, int32_t form, int32_t byte, int32_t value );

	int32_t lanes_widen ( translation& t, ir_type part, int32_t value );

	int32_t lanes_spread ( translation& t, ir_type part, int32_t value );

	int32_t lanes_list ( translation& t, const stock::list < int32_t >& values, bool back );

	int32_t lanes_shift ( translation& t, const lanes_function& called, int32_t value, int32_t count, int32_t place );

	int32_t lanes_fuse ( translation& t, const lanes_function& called, const stock::list < int32_t >& given );

	int32_t lanes_value ( translation& t, const lanes_function& called, ir_type result, const stock::list < int32_t >& given, int32_t place );

	operand lanes_call ( translation& t, const lanes_function& called, int32_t function_type, const stock::list < operand >& arguments, int32_t place );

}
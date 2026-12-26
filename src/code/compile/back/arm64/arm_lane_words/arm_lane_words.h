#pragma once

#include "code/compile/back/arm64/arm_words/arm_words.h"

#define ARM_LANE_WORDS_FORM_COUNT 286
#define ARM_LANE_WORDS_WHOLE 0x40000000u
#define ARM_LANE_WORDS_LONE 0x50000000u
#define ARM_LANE_WORDS_ANY 1
#define ARM_LANE_WORDS_MIDDLE 2
#define ARM_LANE_WORDS_LONG 3

namespace code {

	enum class arm_lane_words_shape : uint8_t {

		SAME,
		SAME_OR_ZERO,
		SAME_ZERO,
		BITS,
		REAL,
		LONG,
		NARROW,
		NARROW_ONE,
		ONE,
		ONE_BITS,
		ONE_WIDER,
		ACROSS,
		REAL_ONE,
		CONVERT,
		RESIZE,
		REAL_NARROW,
		REAL_WIDEN,
		REAL_COMPARE,
		REAL_CHOOSE,
		REAL_FOUR,
		REAL_MOVE,
		SHIFT_RIGHT,
		SHIFT_LEFT,
		SHIFT_WIDEN,
		SHIFT_NARROW,
		JOIN,
		LOOK,
		SPREAD,
		PUT,
		MOVE,
		TAKE,
		NUMBER,
		FIXED_TWO,
		FIXED_THREE,
		BLOCK,
		BLOCK_SPREAD,
		REAL_ACROSS,
		REAL_ZERO,
		DOT,
		BY_LANE,
		REAL_BY_LANE,
		LONG_BY_LANE

	};

	struct arm_lane_words_form {

		const char* name = "";
		arm_lane_words_shape shape = arm_lane_words_shape::SAME;
		uint32_t word = 0;
		uint32_t extra = 0;

	};

	extern const arm_lane_words_form arm_lane_words_forms [ ARM_LANE_WORDS_FORM_COUNT ];

	bool arm_lane_words_lanes ( const stock::list < arm_words_operand >& given, int32_t at );

	bool arm_lane_words_alike ( const stock::list < arm_words_operand >& given, int32_t first, int32_t last );

	bool arm_lane_words_scalar ( const stock::list < arm_words_operand >& given, int32_t at, uint8_t size );

	uint32_t arm_lane_words_whole ( const arm_words_operand& given );

	uint32_t arm_lane_words_size ( const arm_words_operand& given );

	uint32_t arm_lane_words_log ( uint8_t size );

	bool arm_lane_words_lone ( const stock::list < arm_words_operand >& given, int32_t count );

	bool arm_lane_words_takes ( uint32_t sizes, uint8_t size );

	uint32_t arm_lane_words_type ( uint8_t size );

	uint32_t arm_lane_words_spot ( const arm_words_operand& given );

	uint32_t arm_lane_words_registers ( const stock::list < arm_words_operand >& given );

	bool arm_lane_words_real ( const arm_lane_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_lane_words_real_move ( const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_lane_words_convert ( const arm_lane_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_lane_words_shift ( const arm_lane_words_form& form, bool upper, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_lane_words_spread ( const arm_lane_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_lane_words_number ( uint32_t word, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_lane_words_block ( const arm_lane_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_lane_words_by_lane ( const arm_lane_words_form& form, bool upper, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_lane_words_fill ( const arm_lane_words_form& form, bool upper, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_lane_words_encode ( const stock::text& name, const stock::list < arm_words_operand >& given, arm_words_made& out );

}
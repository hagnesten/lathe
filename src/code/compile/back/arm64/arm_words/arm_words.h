#pragma once

#include "code/compile/back/arm64/arm_encode/arm_encode.h"

#define ARM_WORDS_FORM_COUNT 191
#define ARM_WORDS_REGISTER_COUNT 27
#define ARM_WORDS_CALL_COUNT 12
#define ARM_WORDS_BARRIER_COUNT 12
#define ARM_WORDS_CONDITION_COUNT 17
#define ARM_WORDS_SHIFT_COUNT 13
#define ARM_WORDS_AROUND 3u
#define ARM_WORDS_EXTENDS 16u
#define ARM_WORDS_ALWAYS 14u
#define ARM_WORDS_NUMBER_FORM 0x1A000000u
#define ARM_WORDS_LOGIC_NUMBER_FORM 0x18000000u
#define ARM_WORDS_EXTENDED 0x00200000u
#define ARM_WORDS_BITS_WIDE 0x80400000u
#define ARM_WORDS_NEAR_FORM 0x01000000u
#define ARM_WORDS_AFTER 0x00000400u
#define ARM_WORDS_BEFORE 0x00000C00u
#define ARM_WORDS_INDEXED 0x00200800u
#define ARM_WORDS_LITERAL 0x18000000u
#define ARM_WORDS_SUFFIX_BYTE 1
#define ARM_WORDS_SUFFIX_HALF 2

namespace code {

	enum class arm_words_shape : uint8_t {

		SUM,
		SUM_COMPARE,
		SUM_NEGATE,
		LOGIC,
		LOGIC_TEST,
		LOGIC_INVERT,
		MOVE,
		MOVE_PART,
		THREE,
		NEGATE_CARRY,
		THREE_LONG,
		THREE_WIDE,
		CHECK,
		FOUR,
		FOUR_LONG,
		SHIFT,
		TWO,
		TWO_REVERSE,
		BITS,
		EXTRACT,
		EXTEND,
		CHOOSE,
		CHOOSE_SET,
		CHOOSE_ONE,
		COMPARE_IF,
		MEMORY,
		MEMORY_SIGNED,
		MEMORY_NEAR,
		PAIR,
		PAIR_FAR,
		PREPARE,
		PLACE,
		PLACE_TRY,
		PLACE_PAIR,
		PLACE_PAIR_TRY,
		BRANCH,
		BRANCH_TO,
		BRANCH_BACK,
		BRANCH_ZERO,
		BRANCH_BIT,
		NEAR,
		CODE,
		CODE_PLAIN,
		HINT,
		SYSTEM_READ,
		SYSTEM_WRITE,
		BARRIER,
		SYSTEM_CALL,
		FIXED,
		BRANCH_MARK,
		CLAIM,
		CHANGE,
		CHANGE_ONLY

	};

	enum class arm_words_kind : uint8_t {

		REGISTER,
		LANES,
		NUMBER,
		REAL,
		MEMORY,
		SHIFT,
		NAME,
		LIST

	};

	enum class arm_words_mode : uint8_t {

		PLAIN,
		BEFORE,
		AFTER

	};

	enum class arm_words_part : uint8_t {

		WHOLE,
		LOW,
		SLOT,
		SLOT_LOW

	};

	struct arm_words_form {

		const char* name = "";
		arm_words_shape shape = arm_words_shape::FIXED;
		uint32_t word = 0;
		uint32_t extra = 0;

	};

	struct arm_words_name {

		const char* name = "";
		uint32_t value = 0;

	};

	struct arm_words_operand {

		arm_words_kind kind = arm_words_kind::NUMBER;
		int32_t reg = -1;
		int32_t index = -1;
		uint8_t size = 0;
		uint8_t lane_size = 0;
		int32_t lane = -1;
		int32_t count = 0;
		int64_t number = 0;
		double real = 0;
		uint32_t shift = 0;
		int32_t amount = -1;
		bool stack = false;
		bool index_wide = true;
		arm_words_mode mode = arm_words_mode::PLAIN;
		arm_words_part part = arm_words_part::WHOLE;
		stock::text name;

	};

	struct arm_words_made {

		uint32_t word = 0;
		uint8_t aim = 0;
		stock::text name;
		int64_t addend = 0;

	};

	extern const arm_words_form arm_words_forms [ ARM_WORDS_FORM_COUNT ];

	extern const arm_words_name arm_words_registers [ ARM_WORDS_REGISTER_COUNT ];

	extern const arm_words_name arm_words_calls [ ARM_WORDS_CALL_COUNT ];

	extern const arm_words_name arm_words_barriers [ ARM_WORDS_BARRIER_COUNT ];

	extern const arm_words_name arm_words_conditions [ ARM_WORDS_CONDITION_COUNT ];

	extern const arm_words_name arm_words_shifts [ ARM_WORDS_SHIFT_COUNT ];

	bool arm_words_find ( const arm_words_name* names, int32_t count, const stock::text& name, uint32_t& value );

	bool arm_words_form_of ( const stock::text& name, arm_words_form& out );

	bool arm_words_general ( const stock::list < arm_words_operand >& given, int32_t at, uint8_t size, bool stack = false );

	bool arm_words_number ( const stock::list < arm_words_operand >& given, int32_t at, int64_t least, int64_t most );

	bool arm_words_condition ( const stock::list < arm_words_operand >& given, int32_t at, uint32_t& condition );

	uint32_t arm_words_field ( const arm_words_operand& given, int32_t shift );

	uint32_t arm_words_sized ( const arm_words_operand& given, uint8_t size );

	bool arm_words_sum ( uint32_t word, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_logic ( uint32_t word, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_move ( const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_move_part ( uint32_t word, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_shift ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_bits ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_choose ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_compare_if ( uint32_t word, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_memory ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_pair ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_place ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_change ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_branch ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_system ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out );

	bool arm_words_prepare ( const stock::text& name, uint32_t& value );

	bool arm_words_encode ( const stock::text& name, stock::list < arm_words_operand >& given, arm_words_made& out );

}
#include "code/compile/back/arm64/arm_words/arm_words.h"

constinit const code::arm_words_form code::arm_words_forms [ ARM_WORDS_FORM_COUNT ] = {

	{ "add", arm_words_shape::SUM, 0x0B000000u },
	{ "sub", arm_words_shape::SUM, 0x4B000000u },
	{ "adds", arm_words_shape::SUM, 0x2B000000u },
	{ "subs", arm_words_shape::SUM, 0x6B000000u },
	{ "cmn", arm_words_shape::SUM_COMPARE, 0x2B000000u },
	{ "cmp", arm_words_shape::SUM_COMPARE, 0x6B000000u },
	{ "neg", arm_words_shape::SUM_NEGATE, 0x4B000000u },
	{ "negs", arm_words_shape::SUM_NEGATE, 0x6B000000u },
	{ "and", arm_words_shape::LOGIC, 0x0A000000u },
	{ "orr", arm_words_shape::LOGIC, 0x2A000000u },
	{ "eor", arm_words_shape::LOGIC, 0x4A000000u },
	{ "ands", arm_words_shape::LOGIC, 0x6A000000u },
	{ "bic", arm_words_shape::LOGIC, 0x0A200000u },
	{ "orn", arm_words_shape::LOGIC, 0x2A200000u },
	{ "eon", arm_words_shape::LOGIC, 0x4A200000u },
	{ "bics", arm_words_shape::LOGIC, 0x6A200000u },
	{ "tst", arm_words_shape::LOGIC_TEST, 0x6A000000u },
	{ "mvn", arm_words_shape::LOGIC_INVERT, 0x2A200000u },
	{ "mov", arm_words_shape::MOVE, 0 },
	{ "movz", arm_words_shape::MOVE_PART, 0x52800000u },
	{ "movn", arm_words_shape::MOVE_PART, 0x12800000u },
	{ "movk", arm_words_shape::MOVE_PART, 0x72800000u },
	{ "adc", arm_words_shape::THREE, 0x1A000000u },
	{ "adcs", arm_words_shape::THREE, 0x3A000000u },
	{ "sbc", arm_words_shape::THREE, 0x5A000000u },
	{ "sbcs", arm_words_shape::THREE, 0x7A000000u },
	{ "ngc", arm_words_shape::NEGATE_CARRY, 0x5A000000u },
	{ "ngcs", arm_words_shape::NEGATE_CARRY, 0x7A000000u },
	{ "udiv", arm_words_shape::THREE, 0x1AC00800u },
	{ "sdiv", arm_words_shape::THREE, 0x1AC00C00u },
	{ "mul", arm_words_shape::THREE, 0x1B007C00u },
	{ "mneg", arm_words_shape::THREE, 0x1B00FC00u },
	{ "lslv", arm_words_shape::THREE, 0x1AC02000u },
	{ "lsrv", arm_words_shape::THREE, 0x1AC02400u },
	{ "asrv", arm_words_shape::THREE, 0x1AC02800u },
	{ "rorv", arm_words_shape::THREE, 0x1AC02C00u },
	{ "smull", arm_words_shape::THREE_LONG, 0x9B207C00u },
	{ "umull", arm_words_shape::THREE_LONG, 0x9BA07C00u },
	{ "smnegl", arm_words_shape::THREE_LONG, 0x9B20FC00u },
	{ "umnegl", arm_words_shape::THREE_LONG, 0x9BA0FC00u },
	{ "smulh", arm_words_shape::THREE_WIDE, 0x9B407C00u },
	{ "umulh", arm_words_shape::THREE_WIDE, 0x9BC07C00u },
	{ "crc32b", arm_words_shape::CHECK, 0x1AC04000u },
	{ "crc32h", arm_words_shape::CHECK, 0x1AC04400u },
	{ "crc32w", arm_words_shape::CHECK, 0x1AC04800u },
	{ "crc32x", arm_words_shape::CHECK, 0x9AC04C00u },
	{ "crc32cb", arm_words_shape::CHECK, 0x1AC05000u },
	{ "crc32ch", arm_words_shape::CHECK, 0x1AC05400u },
	{ "crc32cw", arm_words_shape::CHECK, 0x1AC05800u },
	{ "crc32cx", arm_words_shape::CHECK, 0x9AC05C00u },
	{ "madd", arm_words_shape::FOUR, 0x1B000000u },
	{ "msub", arm_words_shape::FOUR, 0x1B008000u },
	{ "smaddl", arm_words_shape::FOUR_LONG, 0x9B200000u },
	{ "smsubl", arm_words_shape::FOUR_LONG, 0x9B208000u },
	{ "umaddl", arm_words_shape::FOUR_LONG, 0x9BA00000u },
	{ "umsubl", arm_words_shape::FOUR_LONG, 0x9BA08000u },
	{ "lsl", arm_words_shape::SHIFT, 0x1AC02000u, 0 },
	{ "lsr", arm_words_shape::SHIFT, 0x1AC02400u, 1 },
	{ "asr", arm_words_shape::SHIFT, 0x1AC02800u, 2 },
	{ "ror", arm_words_shape::SHIFT, 0x1AC02C00u, 3 },
	{ "clz", arm_words_shape::TWO, 0x5AC01000u },
	{ "cls", arm_words_shape::TWO, 0x5AC01400u },
	{ "rbit", arm_words_shape::TWO, 0x5AC00000u },
	{ "rev16", arm_words_shape::TWO, 0x5AC00400u },
	{ "rev", arm_words_shape::TWO_REVERSE, 0x5AC00800u },
	{ "rev32", arm_words_shape::TWO, 0xDAC00800u },
	{ "sbfm", arm_words_shape::BITS, 0x13000000u, 0 },
	{ "bfm", arm_words_shape::BITS, 0x33000000u, 0 },
	{ "ubfm", arm_words_shape::BITS, 0x53000000u, 0 },
	{ "sbfx", arm_words_shape::BITS, 0x13000000u, 1 },
	{ "bfxil", arm_words_shape::BITS, 0x33000000u, 1 },
	{ "ubfx", arm_words_shape::BITS, 0x53000000u, 1 },
	{ "sbfiz", arm_words_shape::BITS, 0x13000000u, 2 },
	{ "bfi", arm_words_shape::BITS, 0x33000000u, 2 },
	{ "ubfiz", arm_words_shape::BITS, 0x53000000u, 2 },
	{ "extr", arm_words_shape::EXTRACT, 0x13800000u },
	{ "sxtb", arm_words_shape::EXTEND, 0x13001C00u },
	{ "sxth", arm_words_shape::EXTEND, 0x13003C00u },
	{ "sxtw", arm_words_shape::EXTEND, 0x13007C00u },
	{ "uxtb", arm_words_shape::EXTEND, 0x53001C00u },
	{ "uxth", arm_words_shape::EXTEND, 0x53003C00u },
	{ "csel", arm_words_shape::CHOOSE, 0x1A800000u },
	{ "csinc", arm_words_shape::CHOOSE, 0x1A800400u },
	{ "csinv", arm_words_shape::CHOOSE, 0x5A800000u },
	{ "csneg", arm_words_shape::CHOOSE, 0x5A800400u },
	{ "cset", arm_words_shape::CHOOSE_SET, 0x1A800400u },
	{ "csetm", arm_words_shape::CHOOSE_SET, 0x5A800000u },
	{ "cinc", arm_words_shape::CHOOSE_ONE, 0x1A800400u },
	{ "cinv", arm_words_shape::CHOOSE_ONE, 0x5A800000u },
	{ "cneg", arm_words_shape::CHOOSE_ONE, 0x5A800400u },
	{ "ccmp", arm_words_shape::COMPARE_IF, 0x7A400000u },
	{ "ccmn", arm_words_shape::COMPARE_IF, 0x3A400000u },
	{ "ldr", arm_words_shape::MEMORY, 0x39400000u, 0 },
	{ "str", arm_words_shape::MEMORY, 0x39000000u, 0 },
	{ "ldrb", arm_words_shape::MEMORY, 0x39400000u, 1 },
	{ "strb", arm_words_shape::MEMORY, 0x39000000u, 1 },
	{ "ldrh", arm_words_shape::MEMORY, 0x39400000u, 2 },
	{ "strh", arm_words_shape::MEMORY, 0x39000000u, 2 },
	{ "ldrsb", arm_words_shape::MEMORY_SIGNED, 0x39800000u, 1 },
	{ "ldrsh", arm_words_shape::MEMORY_SIGNED, 0x39800000u, 2 },
	{ "ldrsw", arm_words_shape::MEMORY_SIGNED, 0x39800000u, 4 },
	{ "ldur", arm_words_shape::MEMORY_NEAR, 0x38400000u, 0 },
	{ "stur", arm_words_shape::MEMORY_NEAR, 0x38000000u, 0 },
	{ "ldurb", arm_words_shape::MEMORY_NEAR, 0x38400000u, 1 },
	{ "sturb", arm_words_shape::MEMORY_NEAR, 0x38000000u, 1 },
	{ "ldurh", arm_words_shape::MEMORY_NEAR, 0x38400000u, 2 },
	{ "sturh", arm_words_shape::MEMORY_NEAR, 0x38000000u, 2 },
	{ "ldp", arm_words_shape::PAIR, 0x28400000u },
	{ "stp", arm_words_shape::PAIR, 0x28000000u },
	{ "ldnp", arm_words_shape::PAIR_FAR, 0x28400000u },
	{ "stnp", arm_words_shape::PAIR_FAR, 0x28000000u },
	{ "ldpsw", arm_words_shape::PAIR, 0x68400000u },
	{ "prfm", arm_words_shape::PREPARE, 0xF9800000u },
	{ "ldxr", arm_words_shape::PLACE, 0x085F7C00u, 0 },
	{ "ldxrb", arm_words_shape::PLACE, 0x085F7C00u, 1 },
	{ "ldxrh", arm_words_shape::PLACE, 0x085F7C00u, 2 },
	{ "ldaxr", arm_words_shape::PLACE, 0x085FFC00u, 0 },
	{ "ldaxrb", arm_words_shape::PLACE, 0x085FFC00u, 1 },
	{ "ldaxrh", arm_words_shape::PLACE, 0x085FFC00u, 2 },
	{ "ldar", arm_words_shape::PLACE, 0x08DFFC00u, 0 },
	{ "ldarb", arm_words_shape::PLACE, 0x08DFFC00u, 1 },
	{ "ldarh", arm_words_shape::PLACE, 0x08DFFC00u, 2 },
	{ "stlr", arm_words_shape::PLACE, 0x089FFC00u, 0 },
	{ "stlrb", arm_words_shape::PLACE, 0x089FFC00u, 1 },
	{ "stlrh", arm_words_shape::PLACE, 0x089FFC00u, 2 },
	{ "ldapr", arm_words_shape::PLACE, 0x38BFC000u, 0 },
	{ "ldaprb", arm_words_shape::PLACE, 0x38BFC000u, 1 },
	{ "ldaprh", arm_words_shape::PLACE, 0x38BFC000u, 2 },
	{ "stxr", arm_words_shape::PLACE_TRY, 0x08007C00u, 0 },
	{ "stxrb", arm_words_shape::PLACE_TRY, 0x08007C00u, 1 },
	{ "stxrh", arm_words_shape::PLACE_TRY, 0x08007C00u, 2 },
	{ "stlxr", arm_words_shape::PLACE_TRY, 0x0800FC00u, 0 },
	{ "stlxrb", arm_words_shape::PLACE_TRY, 0x0800FC00u, 1 },
	{ "stlxrh", arm_words_shape::PLACE_TRY, 0x0800FC00u, 2 },
	{ "ldxp", arm_words_shape::PLACE_PAIR, 0x887F0000u },
	{ "ldaxp", arm_words_shape::PLACE_PAIR, 0x887F8000u },
	{ "stxp", arm_words_shape::PLACE_PAIR_TRY, 0x88200000u },
	{ "stlxp", arm_words_shape::PLACE_PAIR_TRY, 0x88208000u },
	{ "b", arm_words_shape::BRANCH, 0x14000000u },
	{ "bl", arm_words_shape::BRANCH, 0x94000000u },
	{ "br", arm_words_shape::BRANCH_TO, 0xD61F0000u },
	{ "blr", arm_words_shape::BRANCH_TO, 0xD63F0000u },
	{ "ret", arm_words_shape::BRANCH_BACK, 0xD65F0000u },
	{ "cbz", arm_words_shape::BRANCH_ZERO, 0x34000000u },
	{ "cbnz", arm_words_shape::BRANCH_ZERO, 0x35000000u },
	{ "tbz", arm_words_shape::BRANCH_BIT, 0x36000000u },
	{ "tbnz", arm_words_shape::BRANCH_BIT, 0x37000000u },
	{ "adr", arm_words_shape::NEAR, 0x10000000u },
	{ "adrp", arm_words_shape::NEAR, 0x90000000u },
	{ "svc", arm_words_shape::CODE, 0xD4000001u },
	{ "hvc", arm_words_shape::CODE, 0xD4000002u },
	{ "smc", arm_words_shape::CODE, 0xD4000003u },
	{ "brk", arm_words_shape::CODE, 0xD4200000u },
	{ "hlt", arm_words_shape::CODE, 0xD4400000u },
	{ "udf", arm_words_shape::CODE_PLAIN, 0 },
	{ "hint", arm_words_shape::HINT, 0xD503201Fu },
	{ "mrs", arm_words_shape::SYSTEM_READ, 0xD5300000u },
	{ "msr", arm_words_shape::SYSTEM_WRITE, 0xD5100000u },
	{ "dmb", arm_words_shape::BARRIER, 0xD50330BFu },
	{ "dsb", arm_words_shape::BARRIER, 0xD503309Fu },
	{ "isb", arm_words_shape::BARRIER, 0xD50330DFu },
	{ "dc", arm_words_shape::SYSTEM_CALL, 0xD5080000u },
	{ "ic", arm_words_shape::SYSTEM_CALL, 0xD5080000u },
	{ "nop", arm_words_shape::FIXED, 0xD503201Fu },
	{ "yield", arm_words_shape::FIXED, 0xD503203Fu },
	{ "wfe", arm_words_shape::FIXED, 0xD503205Fu },
	{ "wfi", arm_words_shape::FIXED, 0xD503207Fu },
	{ "sev", arm_words_shape::FIXED, 0xD503209Fu },
	{ "sevl", arm_words_shape::FIXED, 0xD50320BFu },
	{ "clrex", arm_words_shape::FIXED, 0xD5033F5Fu },
	{ "eret", arm_words_shape::FIXED, 0xD69F03E0u },
	{ "sb", arm_words_shape::FIXED, 0xD50330FFu },
	{ "csdb", arm_words_shape::FIXED, 0xD503229Fu },
	{ "paciasp", arm_words_shape::FIXED, 0xD503233Fu },
	{ "autiasp", arm_words_shape::FIXED, 0xD50323BFu },
	{ "xpaclri", arm_words_shape::FIXED, 0xD50320FFu },
	{ "bti", arm_words_shape::BRANCH_MARK, 0xD503241Fu },
	{ "cas", arm_words_shape::CLAIM, 0x08A07C00u },
	{ "swp", arm_words_shape::CHANGE, 0x38208000u },
	{ "ldadd", arm_words_shape::CHANGE, 0x38200000u },
	{ "ldclr", arm_words_shape::CHANGE, 0x38201000u },
	{ "ldeor", arm_words_shape::CHANGE, 0x38202000u },
	{ "ldset", arm_words_shape::CHANGE, 0x38203000u },
	{ "ldsmax", arm_words_shape::CHANGE, 0x38204000u },
	{ "ldsmin", arm_words_shape::CHANGE, 0x38205000u },
	{ "ldumax", arm_words_shape::CHANGE, 0x38206000u },
	{ "ldumin", arm_words_shape::CHANGE, 0x38207000u },
	{ "stadd", arm_words_shape::CHANGE_ONLY, 0x3820001Fu },
	{ "stclr", arm_words_shape::CHANGE_ONLY, 0x3820101Fu },
	{ "steor", arm_words_shape::CHANGE_ONLY, 0x3820201Fu },
	{ "stset", arm_words_shape::CHANGE_ONLY, 0x3820301Fu }

};

constinit const code::arm_words_name code::arm_words_registers [ ARM_WORDS_REGISTER_COUNT ] = {

	{ "tpidr_el0", 0xBD040u },
	{ "tpidrro_el0", 0xBD060u },
	{ "cntfrq_el0", 0xBE000u },
	{ "cntpct_el0", 0xBE020u },
	{ "cntvct_el0", 0xBE040u },
	{ "cntvctss_el0", 0xBE0C0u },
	{ "fpcr", 0xB4400u },
	{ "fpsr", 0xB4420u },
	{ "nzcv", 0xB4200u },
	{ "daif", 0xB4220u },
	{ "ctr_el0", 0xB0020u },
	{ "dczid_el0", 0xB00E0u },
	{ "midr_el1", 0x80000u },
	{ "mpidr_el1", 0x800A0u },
	{ "id_aa64isar0_el1", 0x80600u },
	{ "id_aa64isar1_el1", 0x80620u },
	{ "id_aa64isar2_el1", 0x80640u },
	{ "id_aa64pfr0_el1", 0x80400u },
	{ "id_aa64pfr1_el1", 0x80420u },
	{ "id_aa64mmfr0_el1", 0x80700u },
	{ "id_aa64mmfr1_el1", 0x80720u },
	{ "id_aa64mmfr2_el1", 0x80740u },
	{ "pmccntr_el0", 0xB9D00u },
	{ "sctlr_el1", 0x81000u },
	{ "sp_el0", 0x84100u },
	{ "currentel", 0x84240u },
	{ "rndr", 0xB2400u }

};

constinit const code::arm_words_name code::arm_words_calls [ ARM_WORDS_CALL_COUNT ] = {

	{ "zva", 0x37420u },
	{ "cvac", 0x37A20u },
	{ "cvau", 0x37B20u },
	{ "cvap", 0x37C20u },
	{ "civac", 0x37E20u },
	{ "ivac", 0x7620u },
	{ "isw", 0x7640u },
	{ "csw", 0x7A40u },
	{ "cisw", 0x7E40u },
	{ "ivau", 0x37520u },
	{ "iallu", 0x7500u },
	{ "ialluis", 0x7100u }

};

constinit const code::arm_words_name code::arm_words_barriers [ ARM_WORDS_BARRIER_COUNT ] = {

	{ "oshld", 1u },
	{ "oshst", 2u },
	{ "osh", 3u },
	{ "nshld", 5u },
	{ "nshst", 6u },
	{ "nsh", 7u },
	{ "ishld", 9u },
	{ "ishst", 10u },
	{ "ish", 11u },
	{ "ld", 13u },
	{ "st", 14u },
	{ "sy", 15u }

};

constinit const code::arm_words_name code::arm_words_conditions [ ARM_WORDS_CONDITION_COUNT ] = {

	{ "eq", 0u },
	{ "ne", 1u },
	{ "cs", 2u },
	{ "hs", 2u },
	{ "cc", 3u },
	{ "lo", 3u },
	{ "mi", 4u },
	{ "pl", 5u },
	{ "vs", 6u },
	{ "vc", 7u },
	{ "hi", 8u },
	{ "ls", 9u },
	{ "ge", 10u },
	{ "lt", 11u },
	{ "gt", 12u },
	{ "le", 13u },
	{ "al", 14u }

};

constinit const code::arm_words_name code::arm_words_shifts [ ARM_WORDS_SHIFT_COUNT ] = {

	{ "lsl", 0u },
	{ "lsr", 1u },
	{ "asr", 2u },
	{ "ror", 3u },
	{ "msl", 4u },
	{ "uxtb", 16u },
	{ "uxth", 17u },
	{ "uxtw", 18u },
	{ "uxtx", 19u },
	{ "sxtb", 20u },
	{ "sxth", 21u },
	{ "sxtw", 22u },
	{ "sxtx", 23u }

};

bool code::arm_words_find ( const arm_words_name* names, int32_t count, const stock::text& name, uint32_t& value ) {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !stock::equal_folded ( name.get ( ), names [ i ].name ) )
			continue;

		value = names [ i ].value;

		return true;

	}

	return false;

}

bool code::arm_words_form_of ( const stock::text& name, arm_words_form& out ) {

	for ( const arm_words_form& one : arm_words_forms ) {

		if ( name == one.name ) {

			out = one;

			return true;

		}

	}

	if ( name.starts ( "b." ) ) {

		uint32_t condition = 0;

		out.shape = arm_words_shape::BRANCH;
		out.word = ARM_BRANCH_IF;

		if ( !arm_words_find ( arm_words_conditions, ARM_WORDS_CONDITION_COUNT, name.part ( 2, name.size ( ) - 2 ), condition ) )
			return false;

		out.word |= condition;

		return true;

	}

	for ( const arm_words_form& one : arm_words_forms ) {

		if ( ( one.shape != arm_words_shape::CLAIM && one.shape != arm_words_shape::CHANGE && one.shape != arm_words_shape::CHANGE_ONLY ) || !name.starts ( one.name ) )
			continue;

		stock::text rest = name.part ( stock::length ( one.name ), name.size ( ) - stock::length ( one.name ) );
		bool claim = one.shape == arm_words_shape::CLAIM;
		int32_t at = 0;

		out = one;

		if ( at < rest.size ( ) && rest [ at ] == 'a' ) {

			out.word |= claim ? 0x00400000u : 0x00800000u;
			at++;

		}

		if ( at < rest.size ( ) && rest [ at ] == 'l' ) {

			out.word |= claim ? 0x00008000u : 0x00400000u;
			at++;

		}

		if ( at < rest.size ( ) && ( rest [ at ] == 'b' || rest [ at ] == 'h' ) )
			out.extra = rest [ at++ ] == 'b' ? ARM_WORDS_SUFFIX_BYTE : ARM_WORDS_SUFFIX_HALF;

		if ( at == rest.size ( ) )
			return true;

	}

	return false;

}

bool code::arm_words_general ( const stock::list < arm_words_operand >& given, int32_t at, uint8_t size, bool stack ) {

	return at < given.count ( ) && given [ at ].kind == arm_words_kind::REGISTER && given [ at ].reg <= ARM_SP && ( size == 0 || given [ at ].size == size ) && ( stack || !given [ at ].stack );

}

bool code::arm_words_number ( const stock::list < arm_words_operand >& given, int32_t at, int64_t least, int64_t most ) {

	return at < given.count ( ) && given [ at ].kind == arm_words_kind::NUMBER && given [ at ].number >= least && given [ at ].number <= most;

}

bool code::arm_words_condition ( const stock::list < arm_words_operand >& given, int32_t at, uint32_t& condition ) {

	return at == given.count ( ) - 1 && given [ at ].kind == arm_words_kind::NAME && arm_words_find ( arm_words_conditions, ARM_WORDS_CONDITION_COUNT, given [ at ].name, condition );

}

uint32_t code::arm_words_field ( const arm_words_operand& given, int32_t shift ) {

	return arm_encode_field ( given.reg ) << shift;

}

uint32_t code::arm_words_sized ( const arm_words_operand& given, uint8_t size ) {

	return static_cast < uint32_t > ( arm_encode_log ( size != 0 ? size : given.size ) ) << 30;

}

bool code::arm_words_sum ( uint32_t word, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	int32_t count = given.count ( );
	bool sets = ( word & 0x20000000u ) != 0;

	if ( !arm_words_general ( given, 0, 0, !sets ) || !arm_words_general ( given, 1, given [ 0 ].size, true ) || count < 3 || count > 4 || ( count == 4 && given [ 3 ].kind != arm_words_kind::SHIFT ) )
		return false;

	uint32_t registers = arm_words_field ( given [ 0 ], 0 ) | arm_words_field ( given [ 1 ], 5 ) | ( given [ 0 ].size == 8 ? ARM_ENCODE_WIDE : 0u );
	uint32_t amount = count == 4 && given [ 3 ].amount > 0 ? static_cast < uint32_t > ( given [ 3 ].amount ) : 0u;

	if ( given [ 2 ].kind == arm_words_kind::NAME && given [ 2 ].part == arm_words_part::LOW && count == 3 ) {

		out.word = ( word ^ ARM_WORDS_NUMBER_FORM ) | registers;
		out.aim = ARM_ENCODE_PAGE_ADD;
		out.name = given [ 2 ].name;
		out.addend = given [ 2 ].number;

		return true;

	}

	if ( given [ 2 ].kind == arm_words_kind::NUMBER ) {

		int64_t number = given [ 2 ].number;

		if ( count == 4 && ( given [ 3 ].shift != 0 || ( amount != 0 && amount != 12 ) ) )
			return false;

		number *= amount == 12 ? 4096 : 1;

		if ( number < 0 ) {

			word ^= 0x40000000u;
			number = -number;

		}

		if ( !arm_encode_is_sum ( number ) || ( given [ 1 ].reg == ARM_SP && !given [ 1 ].stack ) )
			return false;

		out.word = ( word ^ ARM_WORDS_NUMBER_FORM ) | registers | ( number < 4096 ? static_cast < uint32_t > ( number ) << 10 : 0x400000u | static_cast < uint32_t > ( number >> 12 ) << 10 );

		return true;

	}

	if ( !arm_words_general ( given, 2, 0 ) )
		return false;

	bool extends = count == 4 && given [ 3 ].shift >= ARM_WORDS_EXTENDS;

	registers |= arm_words_field ( given [ 2 ], 16 );

	if ( extends || given [ 0 ].stack || given [ 1 ].stack ) {

		uint32_t extend = extends ? given [ 3 ].shift - ARM_WORDS_EXTENDS : given [ 0 ].size == 8 ? 3u : 2u;

		if ( amount > 4 || ( count == 4 && !extends && given [ 3 ].shift != 0 ) || ( given [ 2 ].size == 8 && ( extend & 3u ) != 3u ) )
			return false;

		out.word = word | ARM_WORDS_EXTENDED | registers | extend << 13 | amount << 10;

		return true;

	}

	if ( given [ 2 ].size != given [ 0 ].size || ( count == 4 && given [ 3 ].shift > 2 ) || amount >= given [ 0 ].size * 8u )
		return false;

	out.word = word | registers | ( count == 4 ? given [ 3 ].shift << 22 : 0u ) | amount << 10;

	return true;

}

bool code::arm_words_logic ( uint32_t word, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	int32_t count = given.count ( );

	if ( !arm_words_general ( given, 0, 0, true ) || !arm_words_general ( given, 1, given [ 0 ].size ) || count < 3 || count > 4 )
		return false;

	uint8_t size = given [ 0 ].size;
	uint32_t registers = arm_words_field ( given [ 0 ], 0 ) | arm_words_field ( given [ 1 ], 5 ) | ( size == 8 ? ARM_ENCODE_WIDE : 0u );

	if ( given [ 2 ].kind == arm_words_kind::NUMBER ) {

		uint64_t number = static_cast < uint64_t > ( given [ 2 ].number );
		uint32_t field = 0;

		if ( word & ARM_INVERT )
			number = ~number;

		if ( count != 3 || !arm_encode_logical ( number, size, field ) )
			return false;

		out.word = ( ( word & ~ARM_INVERT ) ^ ARM_WORDS_LOGIC_NUMBER_FORM ) | registers | field << 10;

		return true;

	}

	if ( given [ 0 ].stack || !arm_words_general ( given, 2, size ) || ( count == 4 && ( given [ 3 ].kind != arm_words_kind::SHIFT || given [ 3 ].shift > ARM_WORDS_AROUND || given [ 3 ].amount < 0 || given [ 3 ].amount >= size * 8 ) ) )
		return false;

	out.word = word | registers | arm_words_field ( given [ 2 ], 16 ) | ( count == 4 ? given [ 3 ].shift << 22 | static_cast < uint32_t > ( given [ 3 ].amount ) << 10 : 0u );

	return true;

}

bool code::arm_words_move ( const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	if ( given.count ( ) != 2 || !arm_words_general ( given, 0, 0, true ) )
		return false;

	uint8_t size = given [ 0 ].size;
	uint32_t wide = size == 8 ? ARM_ENCODE_WIDE : 0u;

	if ( given [ 1 ].kind == arm_words_kind::NUMBER ) {

		encode_output made;
		uint64_t number = static_cast < uint64_t > ( given [ 1 ].number );

		if ( size == 4 )
			number &= 0xFFFFFFFFull;

		if ( given [ 0 ].stack || arm_encode_steps ( number, size ) != 1 )
			return false;

		arm_encode_number ( made, given [ 0 ].reg, number, size );

		for ( int32_t i = 0; i < 4; i++ )
			out.word |= static_cast < uint32_t > ( made.bytes [ i ] ) << ( i * 8 );

		return true;

	}

	if ( !arm_words_general ( given, 1, size, true ) )
		return false;

	if ( given [ 0 ].stack || given [ 1 ].stack )
		out.word = ARM_ADD_NUMBER | wide | arm_words_field ( given [ 1 ], 5 ) | arm_words_field ( given [ 0 ], 0 );
	else
		out.word = ARM_ORR | wide | ARM_ENCODE_FIRST_ZERO | arm_words_field ( given [ 1 ], 16 ) | arm_words_field ( given [ 0 ], 0 );

	return true;

}

bool code::arm_words_move_part ( uint32_t word, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	int32_t count = given.count ( );

	if ( !arm_words_general ( given, 0, 0 ) || !arm_words_number ( given, 1, 0, 65535 ) || count > 3 || ( count == 3 && ( given [ 2 ].kind != arm_words_kind::SHIFT || given [ 2 ].shift != 0 || given [ 2 ].amount < 0 || given [ 2 ].amount % 16 != 0 || given [ 2 ].amount >= given [ 0 ].size * 8 ) ) )
		return false;

	out.word = word | ( given [ 0 ].size == 8 ? ARM_ENCODE_WIDE : 0u ) | static_cast < uint32_t > ( given [ 1 ].number ) << 5 | ( count == 3 ? static_cast < uint32_t > ( given [ 2 ].amount / 16 ) << 21 : 0u ) | arm_words_field ( given [ 0 ], 0 );

	return true;

}

bool code::arm_words_shift ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	if ( given.count ( ) != 3 || !arm_words_general ( given, 0, 0 ) || !arm_words_general ( given, 1, given [ 0 ].size ) )
		return false;

	uint32_t bits = given [ 0 ].size * 8u;
	uint32_t registers = arm_words_field ( given [ 0 ], 0 ) | arm_words_field ( given [ 1 ], 5 );

	if ( given [ 2 ].kind == arm_words_kind::REGISTER ) {

		if ( !arm_words_general ( given, 2, given [ 0 ].size ) )
			return false;

		out.word = form.word | ( bits == 64 ? ARM_ENCODE_WIDE : 0u ) | registers | arm_words_field ( given [ 2 ], 16 );

		return true;

	}

	if ( !arm_words_number ( given, 2, 0, bits - 1 ) )
		return false;

	uint32_t amount = static_cast < uint32_t > ( given [ 2 ].number );

	registers |= bits == 64 ? ARM_WORDS_BITS_WIDE : 0u;

	switch ( form.extra ) {

		case 0: out.word = ARM_BITS_UNSIGNED | registers | ( ( bits - amount ) % bits ) << 16 | ( bits - 1 - amount ) << 10; break;
		case 1: out.word = ARM_BITS_UNSIGNED | registers | amount << 16 | ( bits - 1 ) << 10; break;
		case 2: out.word = ARM_BITS_SIGNED | registers | amount << 16 | ( bits - 1 ) << 10; break;
		default: out.word = ARM_EXTRACT | registers | arm_words_field ( given [ 1 ], 16 ) | amount << 10; break;

	}

	return true;

}

bool code::arm_words_bits ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	if ( given.count ( ) != 4 || !arm_words_general ( given, 0, 0 ) || !arm_words_general ( given, 1, given [ 0 ].size ) )
		return false;

	int64_t bits = given [ 0 ].size * 8;

	if ( !arm_words_number ( given, 2, 0, bits - 1 ) || !arm_words_number ( given, 3, form.extra == 0 ? 0 : 1, form.extra == 0 ? bits - 1 : bits - given [ 2 ].number ) )
		return false;

	int64_t turn = form.extra == 2 ? ( bits - given [ 2 ].number ) % bits : given [ 2 ].number;
	int64_t last = form.extra == 0 ? given [ 3 ].number : form.extra == 1 ? given [ 2 ].number + given [ 3 ].number - 1 : given [ 3 ].number - 1;

	out.word = form.word | ( bits == 64 ? ARM_WORDS_BITS_WIDE : 0u ) | static_cast < uint32_t > ( turn ) << 16 | static_cast < uint32_t > ( last ) << 10 | arm_words_field ( given [ 1 ], 5 ) | arm_words_field ( given [ 0 ], 0 );

	return true;

}

bool code::arm_words_choose ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	uint32_t condition = 0;
	int32_t registers = form.shape == arm_words_shape::CHOOSE ? 3 : form.shape == arm_words_shape::CHOOSE_ONE ? 2 : 1;

	if ( given.count ( ) != registers + 1 || !arm_words_condition ( given, registers, condition ) || !arm_words_general ( given, 0, 0 ) )
		return false;

	for ( int32_t i = 1; i < registers; i++ )
		if ( !arm_words_general ( given, i, given [ 0 ].size ) )
			return false;

	if ( registers < 3 && condition >= ARM_WORDS_ALWAYS )
		return false;

	uint32_t first = registers == 1 ? 31u : arm_words_field ( given [ 1 ], 0 );
	uint32_t second = registers == 3 ? arm_words_field ( given [ 2 ], 0 ) : first;

	out.word = form.word | ( given [ 0 ].size == 8 ? ARM_ENCODE_WIDE : 0u ) | second << 16 | ( registers == 3 ? condition : condition ^ 1u ) << 12 | first << 5 | arm_words_field ( given [ 0 ], 0 );

	return true;

}

bool code::arm_words_compare_if ( uint32_t word, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	uint32_t condition = 0;

	if ( given.count ( ) != 4 || !arm_words_general ( given, 0, 0 ) || !arm_words_number ( given, 2, 0, 15 ) || !arm_words_condition ( given, 3, condition ) )
		return false;

	if ( arm_words_number ( given, 1, 0, 31 ) )
		word |= 0x800u | static_cast < uint32_t > ( given [ 1 ].number ) << 16;
	else if ( arm_words_general ( given, 1, given [ 0 ].size ) )
		word |= arm_words_field ( given [ 1 ], 16 );
	else
		return false;

	out.word = word | ( given [ 0 ].size == 8 ? ARM_ENCODE_WIDE : 0u ) | condition << 12 | arm_words_field ( given [ 0 ], 5 ) | static_cast < uint32_t > ( given [ 2 ].number );

	return true;

}

bool code::arm_words_memory ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	bool prepares = form.shape == arm_words_shape::PREPARE;
	uint32_t word = form.word;
	uint32_t into = 0;

	if ( given.count ( ) != 2 )
		return false;

	if ( prepares ) {

		if ( given [ 0 ].kind == arm_words_kind::NUMBER )
			into = static_cast < uint32_t > ( given [ 0 ].number ) & 31u;
		else if ( given [ 0 ].kind != arm_words_kind::NAME || !arm_words_prepare ( given [ 0 ].name, into ) )
			return false;

	} else if ( given [ 0 ].kind != arm_words_kind::REGISTER || given [ 0 ].stack ) {

		return false;

	} else {

		into = arm_words_field ( given [ 0 ], 0 );

	}

	const arm_words_operand& at = given [ 1 ];
	bool lanes = !prepares && given [ 0 ].reg >= ARM_V0;
	uint8_t size = prepares ? 8 : form.extra != 0 ? static_cast < uint8_t > ( form.extra ) : given [ 0 ].size;

	if ( lanes && form.extra != 0 )
		return false;

	if ( at.kind == arm_words_kind::NAME && at.part == arm_words_part::WHOLE && form.extra == 0 && !prepares && ( word & 0x00400000u ) ) {

		if ( size < 4 )
			return false;

		out.word = ARM_WORDS_LITERAL | static_cast < uint32_t > ( arm_encode_log ( size ) - 2 ) << 30 | ( lanes ? ARM_LANE_REGISTER : 0u ) | into;
		out.aim = ARM_ENCODE_BRANCH_SHORT;
		out.name = at.name;

		return true;

	}

	if ( at.kind != arm_words_kind::MEMORY )
		return false;

	if ( form.shape == arm_words_shape::MEMORY_SIGNED && given [ 0 ].size == 4 )
		word |= 0x00400000u;

	if ( !prepares )
		word |= size == 16 ? 0x00800000u : static_cast < uint32_t > ( arm_encode_log ( size ) ) << 30;

	word |= ( lanes ? ARM_LANE_REGISTER : 0u ) | arm_words_field ( at, 5 ) | into;

	uint32_t near = word & ~ARM_WORDS_NEAR_FORM;

	if ( at.part != arm_words_part::WHOLE ) {

		out.word = word;
		out.aim = at.part == arm_words_part::SLOT_LOW ? ARM_ENCODE_SLOT_LOAD : ARM_ENCODE_PAGE_LOAD;
		out.name = at.name;
		out.addend = at.number;

		return form.shape != arm_words_shape::MEMORY_NEAR;

	}

	if ( at.index >= 0 ) {

		uint32_t extend = at.amount < 0 && at.shift == 0 ? 3u : at.shift == 0 ? 3u : at.shift - ARM_WORDS_EXTENDS;
		bool scaled = at.amount > 0;

		if ( at.mode != arm_words_mode::PLAIN || form.shape == arm_words_shape::MEMORY_NEAR || ( at.shift != 0 && at.shift < ARM_WORDS_EXTENDS ) || ( scaled && at.amount != arm_encode_log ( size ) ) || at.index_wide != ( ( extend & 3u ) == 3u ) )
			return false;

		out.word = near | ARM_WORDS_INDEXED | arm_encode_field ( at.index ) << 16 | extend << 13 | ( scaled ? 0x1000u : 0u );

		return true;

	}

	bool close = at.number >= -256 && at.number < 256;

	if ( at.mode != arm_words_mode::PLAIN ) {

		out.word = near | static_cast < uint32_t > ( at.number & 0x1FF ) << 12 | ( at.mode == arm_words_mode::AFTER ? ARM_WORDS_AFTER : ARM_WORDS_BEFORE );

		return close && !prepares && form.shape != arm_words_shape::MEMORY_NEAR;

	}

	if ( form.shape != arm_words_shape::MEMORY_NEAR && at.number >= 0 && at.number % size == 0 && at.number / size < 4096 ) {

		out.word = word | static_cast < uint32_t > ( at.number / size ) << 10;

		return true;

	}

	out.word = near | static_cast < uint32_t > ( at.number & 0x1FF ) << 12;

	return close;

}

bool code::arm_words_pair ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	if ( given.count ( ) != 3 || given [ 0 ].kind != arm_words_kind::REGISTER || given [ 1 ].kind != arm_words_kind::REGISTER || given [ 0 ].size != given [ 1 ].size || given [ 0 ].stack || given [ 1 ].stack || ( given [ 0 ].reg >= ARM_V0 ) != ( given [ 1 ].reg >= ARM_V0 ) || given [ 2 ].kind != arm_words_kind::MEMORY || given [ 2 ].index >= 0 || given [ 2 ].part != arm_words_part::WHOLE )
		return false;

	const arm_words_operand& at = given [ 2 ];
	bool lanes = given [ 0 ].reg >= ARM_V0;
	bool halves = ( form.word & 0x40000000u ) != 0;
	int64_t size = halves ? 4 : given [ 0 ].size;
	uint32_t mode = at.mode == arm_words_mode::AFTER ? 1u : at.mode == arm_words_mode::BEFORE ? 3u : form.shape == arm_words_shape::PAIR_FAR ? 0u : 2u;

	if ( size < 4 || at.number % size != 0 || at.number / size < -64 || at.number / size > 63 || ( halves && ( lanes || given [ 0 ].size != 8 ) ) )
		return false;

	out.word = form.word | mode << 23 | ( lanes ? ARM_LANE_REGISTER | static_cast < uint32_t > ( arm_encode_log ( given [ 0 ].size ) - 2 ) << 30 : size == 8 ? ARM_ENCODE_WIDE : 0u );
	out.word |= static_cast < uint32_t > ( at.number / size & 127 ) << 15 | arm_words_field ( given [ 1 ], 10 ) | arm_words_field ( at, 5 ) | arm_words_field ( given [ 0 ], 0 );

	return true;

}

bool code::arm_words_place ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	bool tries = form.shape == arm_words_shape::PLACE_TRY || form.shape == arm_words_shape::PLACE_PAIR_TRY;
	bool pair = form.shape == arm_words_shape::PLACE_PAIR || form.shape == arm_words_shape::PLACE_PAIR_TRY;
	int32_t first = tries ? 1 : 0;
	int32_t last = first + ( pair ? 2 : 1 );

	if ( given.count ( ) != last + 1 || !arm_words_general ( given, first, form.extra != 0 ? 4 : 0 ) || ( tries && !arm_words_general ( given, 0, 4 ) ) || ( pair && !arm_words_general ( given, first + 1, given [ first ].size ) ) )
		return false;

	const arm_words_operand& at = given [ last ];

	if ( at.kind != arm_words_kind::MEMORY || at.index >= 0 || at.number != 0 || at.mode != arm_words_mode::PLAIN || at.part != arm_words_part::WHOLE )
		return false;

	out.word = form.word | ( pair ? ( given [ first ].size == 8 ? 0x40000000u : 0u ) | arm_words_field ( given [ first + 1 ], 10 ) : arm_words_sized ( given [ first ], static_cast < uint8_t > ( form.extra ) ) );
	out.word |= ( tries ? arm_words_field ( given [ 0 ], 16 ) : 0u ) | arm_words_field ( at, 5 ) | arm_words_field ( given [ first ], 0 );

	return true;

}

bool code::arm_words_change ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	bool only = form.shape == arm_words_shape::CHANGE_ONLY;
	int32_t last = only ? 1 : 2;

	if ( given.count ( ) != last + 1 || !arm_words_general ( given, 0, form.extra != 0 ? 4 : 0 ) || ( !only && !arm_words_general ( given, 1, given [ 0 ].size ) ) || given [ last ].kind != arm_words_kind::MEMORY || given [ last ].number != 0 || given [ last ].index >= 0 || given [ last ].mode != arm_words_mode::PLAIN )
		return false;

	out.word = form.word | arm_words_sized ( given [ 0 ], static_cast < uint8_t > ( form.extra ) ) | arm_words_field ( given [ 0 ], 16 ) | arm_words_field ( given [ last ], 5 ) | ( only ? 0u : arm_words_field ( given [ 1 ], 0 ) );

	return true;

}

bool code::arm_words_branch ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	int32_t last = given.count ( ) - 1;

	out.word = form.word;

	switch ( form.shape ) {

		case arm_words_shape::BRANCH_BACK:

			if ( last > 0 || ( last == 0 && !arm_words_general ( given, 0, 8 ) ) )
				return false;

			out.word |= last < 0 ? static_cast < uint32_t > ( ARM_X30 ) << 5 : arm_words_field ( given [ 0 ], 5 );

			return true;

		case arm_words_shape::BRANCH_TO:

			out.word |= last == 0 ? arm_words_field ( given [ 0 ], 5 ) : 0u;

			return last == 0 && arm_words_general ( given, 0, 8 );

		case arm_words_shape::BRANCH:

			out.aim = form.word >= ARM_BRANCH_IF && form.word < ARM_BRANCH_LINK ? ARM_ENCODE_BRANCH_SHORT : ARM_ENCODE_BRANCH;

			if ( last != 0 )
				return false;

			break;

		case arm_words_shape::BRANCH_ZERO:

			out.aim = ARM_ENCODE_BRANCH_SHORT;

			if ( last != 1 || !arm_words_general ( given, 0, 0 ) )
				return false;

			out.word |= ( given [ 0 ].size == 8 ? ARM_ENCODE_WIDE : 0u ) | arm_words_field ( given [ 0 ], 0 );

			break;

		case arm_words_shape::BRANCH_BIT: {

			out.aim = ARM_ENCODE_BRANCH_TEST;

			if ( last != 2 || !arm_words_general ( given, 0, 0 ) || !arm_words_number ( given, 1, 0, given [ 0 ].size * 8 - 1 ) )
				return false;

			uint32_t bit = static_cast < uint32_t > ( given [ 1 ].number );

			out.word |= ( bit >> 5 ) << 31 | ( bit & 31u ) << 19 | arm_words_field ( given [ 0 ], 0 );

			break;

		}

		default:

			if ( last != 1 || !arm_words_general ( given, 0, 8 ) )
				return false;

			out.aim = form.word == ARM_PAGE ? given [ 1 ].part == arm_words_part::SLOT ? ARM_ENCODE_SLOT_PAGE : ARM_ENCODE_PAGE : ARM_ENCODE_NEAR;
			out.word |= arm_words_field ( given [ 0 ], 0 );

			break;

	}

	out.name = given [ last ].name;
	out.addend = given [ last ].number;

	return given [ last ].kind == arm_words_kind::NAME;

}

bool code::arm_words_prepare ( const stock::text& name, uint32_t& value ) {

	const char* kinds [ 3 ] = { "pldl", "plil", "pstl" };

	for ( uint32_t i = 0; i < 3; i++ ) {

		if ( !name.starts ( kinds [ i ] ) || name.size ( ) < 9 || name [ 4 ] < '1' || name [ 4 ] > '3' )
			continue;

		value = i << 3 | static_cast < uint32_t > ( name [ 4 ] - '1' ) << 1 | ( name.ends ( "strm" ) ? 1u : 0u );

		return name.ends ( "strm" ) || name.ends ( "keep" );

	}

	return false;

}

bool code::arm_words_system ( const arm_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	uint32_t value = 0;
	int32_t count = given.count ( );

	out.word = form.word;

	switch ( form.shape ) {

		case arm_words_shape::BARRIER:

			value = 15;

			if ( count == 1 && given [ 0 ].kind == arm_words_kind::NAME && !arm_words_find ( arm_words_barriers, ARM_WORDS_BARRIER_COUNT, given [ 0 ].name, value ) )
				return false;

			if ( count == 1 && given [ 0 ].kind == arm_words_kind::NUMBER )
				value = static_cast < uint32_t > ( given [ 0 ].number ) & 15u;

			out.word |= value << 8;

			return count <= 1;

		case arm_words_shape::SYSTEM_CALL:

			if ( count < 1 || count > 2 || given [ 0 ].kind != arm_words_kind::NAME || !arm_words_find ( arm_words_calls, ARM_WORDS_CALL_COUNT, given [ 0 ].name, value ) || ( count == 2 && !arm_words_general ( given, 1, 8 ) ) )
				return false;

			out.word |= value | ( count == 2 ? arm_words_field ( given [ 1 ], 0 ) : 31u );

			return true;

		case arm_words_shape::SYSTEM_READ:
		case arm_words_shape::SYSTEM_WRITE: {

			int32_t named = form.shape == arm_words_shape::SYSTEM_READ ? 1 : 0;

			if ( count != 2 || given [ named ].kind != arm_words_kind::NAME || !arm_words_general ( given, 1 - named, 8 ) )
				return false;

			const stock::text& name = given [ named ].name;

			if ( !arm_words_find ( arm_words_registers, ARM_WORDS_REGISTER_COUNT, name, value ) ) {

				uint32_t parts [ 5 ] = { };
				int32_t part = 0;

				if ( stock::lower ( name [ 0 ] ) != 's' )
					return false;

				for ( int32_t i = 1; i < name.size ( ); i++ ) {

					char one = stock::lower ( name [ i ] );

					if ( one == '_' )
						part++;
					else if ( one >= '0' && one <= '9' && part < 5 )
						parts [ part ] = parts [ part ] * 10 + static_cast < uint32_t > ( one - '0' );
					else if ( one != 'c' )
						return false;

				}

				if ( part != 4 || parts [ 0 ] < 2 || parts [ 0 ] > 3 || parts [ 1 ] > 7 || parts [ 2 ] > 15 || parts [ 3 ] > 15 || parts [ 4 ] > 7 )
					return false;

				value = ( parts [ 0 ] - 2 ) << 19 | parts [ 1 ] << 16 | parts [ 2 ] << 12 | parts [ 3 ] << 8 | parts [ 4 ] << 5;

			}

			out.word |= value | arm_words_field ( given [ 1 - named ], 0 );

			return true;

		}

		case arm_words_shape::CODE:

			if ( count != 1 || !arm_words_number ( given, 0, 0, 65535 ) )
				return false;

			out.word |= static_cast < uint32_t > ( given [ 0 ].number ) << 5;

			return true;

		case arm_words_shape::CODE_PLAIN:

			out.word |= count == 1 ? static_cast < uint32_t > ( given [ 0 ].number ) & 65535u : 0u;

			return count == 1 && arm_words_number ( given, 0, 0, 65535 );

		case arm_words_shape::HINT:

			out.word |= count == 1 ? static_cast < uint32_t > ( given [ 0 ].number ) << 5 : 0u;

			return count == 1 && arm_words_number ( given, 0, 0, 127 );

		case arm_words_shape::BRANCH_MARK:

			if ( count == 1 )
				out.word |= given [ 0 ].name == "c" ? 0x40u : given [ 0 ].name == "j" ? 0x80u : given [ 0 ].name == "jc" ? 0xC0u : 0u;

			return count <= 1;

		default:

			return count == 0;

	}

}

bool code::arm_words_encode ( const stock::text& name, stock::list < arm_words_operand >& given, arm_words_made& out ) {

	arm_words_form form;
	arm_words_operand zero;
	int32_t count = given.count ( );

	if ( !arm_words_form_of ( name, form ) )
		return false;

	zero.kind = arm_words_kind::REGISTER;
	zero.reg = ARM_SP;
	zero.size = count > 0 ? given [ 0 ].size : 8;

	uint32_t wide = zero.size == 8 ? ARM_ENCODE_WIDE : 0u;

	switch ( form.shape ) {

		case arm_words_shape::SUM: return arm_words_sum ( form.word, given, out );
		case arm_words_shape::SUM_COMPARE: given.insert ( 0, zero ); return arm_words_sum ( form.word, given, out );
		case arm_words_shape::SUM_NEGATE: given.insert ( count > 0 ? 1 : 0, zero ); return arm_words_sum ( form.word, given, out );
		case arm_words_shape::LOGIC: return arm_words_logic ( form.word, given, out );
		case arm_words_shape::LOGIC_TEST: given.insert ( 0, zero ); return arm_words_logic ( form.word, given, out );
		case arm_words_shape::LOGIC_INVERT: given.insert ( count > 0 ? 1 : 0, zero ); return arm_words_logic ( form.word, given, out );
		case arm_words_shape::MOVE: return arm_words_move ( given, out );
		case arm_words_shape::MOVE_PART: return arm_words_move_part ( form.word, given, out );
		case arm_words_shape::SHIFT: return arm_words_shift ( form, given, out );
		case arm_words_shape::BITS: return arm_words_bits ( form, given, out );
		case arm_words_shape::CHOOSE:
		case arm_words_shape::CHOOSE_SET:
		case arm_words_shape::CHOOSE_ONE: return arm_words_choose ( form, given, out );
		case arm_words_shape::COMPARE_IF: return arm_words_compare_if ( form.word, given, out );
		case arm_words_shape::MEMORY:
		case arm_words_shape::MEMORY_SIGNED:
		case arm_words_shape::MEMORY_NEAR:
		case arm_words_shape::PREPARE: return arm_words_memory ( form, given, out );
		case arm_words_shape::PAIR:
		case arm_words_shape::PAIR_FAR: return arm_words_pair ( form, given, out );
		case arm_words_shape::PLACE:
		case arm_words_shape::PLACE_TRY:
		case arm_words_shape::PLACE_PAIR:
		case arm_words_shape::PLACE_PAIR_TRY: return arm_words_place ( form, given, out );
		case arm_words_shape::CLAIM:
		case arm_words_shape::CHANGE:
		case arm_words_shape::CHANGE_ONLY: return arm_words_change ( form, given, out );
		case arm_words_shape::BRANCH:
		case arm_words_shape::BRANCH_TO:
		case arm_words_shape::BRANCH_BACK:
		case arm_words_shape::BRANCH_ZERO:
		case arm_words_shape::BRANCH_BIT:
		case arm_words_shape::NEAR: return arm_words_branch ( form, given, out );
		case arm_words_shape::NEGATE_CARRY:

			out.word = count == 2 ? form.word | wide | ARM_ENCODE_FIRST_ZERO | arm_words_field ( given [ 1 ], 16 ) | arm_words_field ( given [ 0 ], 0 ) : 0u;

			return count == 2 && arm_words_general ( given, 0, 0 ) && arm_words_general ( given, 1, given [ 0 ].size );

		case arm_words_shape::THREE:
		case arm_words_shape::THREE_LONG:
		case arm_words_shape::THREE_WIDE:
		case arm_words_shape::CHECK:
		case arm_words_shape::FOUR:
		case arm_words_shape::FOUR_LONG: {

			bool four = form.shape == arm_words_shape::FOUR || form.shape == arm_words_shape::FOUR_LONG;
			bool longer = form.shape == arm_words_shape::THREE_LONG || form.shape == arm_words_shape::FOUR_LONG;
			bool check = form.shape == arm_words_shape::CHECK;
			uint8_t outer = longer || form.shape == arm_words_shape::THREE_WIDE ? 8 : check ? 4 : 0;
			uint8_t inner = longer ? 4 : zero.size;

			if ( count != ( four ? 4 : 3 ) || !arm_words_general ( given, 0, outer ) || !arm_words_general ( given, 1, inner ) || !arm_words_general ( given, 2, check && ( form.word & ARM_ENCODE_WIDE ) ? 8 : inner ) || ( four && !arm_words_general ( given, 3, zero.size ) ) )
				return false;

			out.word = form.word | ( check ? 0u : wide ) | arm_words_field ( given [ 2 ], 16 ) | ( four ? arm_words_field ( given [ 3 ], 10 ) : 0u ) | arm_words_field ( given [ 1 ], 5 ) | arm_words_field ( given [ 0 ], 0 );

			return true;

		}

		case arm_words_shape::TWO:
		case arm_words_shape::TWO_REVERSE:

			if ( count != 2 || !arm_words_general ( given, 0, form.word & ARM_ENCODE_WIDE ? 8 : 0 ) || !arm_words_general ( given, 1, given [ 0 ].size ) )
				return false;

			out.word = form.word | wide | ( form.shape == arm_words_shape::TWO_REVERSE && wide ? 0x400u : 0u ) | arm_words_field ( given [ 1 ], 5 ) | arm_words_field ( given [ 0 ], 0 );

			return true;

		case arm_words_shape::EXTRACT:

			if ( count != 4 || !arm_words_general ( given, 0, 0 ) || !arm_words_general ( given, 1, zero.size ) || !arm_words_general ( given, 2, zero.size ) || !arm_words_number ( given, 3, 0, zero.size * 8 - 1 ) )
				return false;

			out.word = form.word | ( wide ? ARM_WORDS_BITS_WIDE : 0u ) | arm_words_field ( given [ 2 ], 16 ) | static_cast < uint32_t > ( given [ 3 ].number ) << 10 | arm_words_field ( given [ 1 ], 5 ) | arm_words_field ( given [ 0 ], 0 );

			return true;

		case arm_words_shape::EXTEND:

			if ( count != 2 || !arm_words_general ( given, 0, 0 ) || !arm_words_general ( given, 1, 4 ) )
				return false;

			out.word = form.word | ( wide ? ARM_WORDS_BITS_WIDE : 0u ) | arm_words_field ( given [ 1 ], 5 ) | arm_words_field ( given [ 0 ], 0 );

			return true;

		default: return arm_words_system ( form, given, out );

	}

}
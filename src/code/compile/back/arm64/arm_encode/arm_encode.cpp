#include "code/compile/back/arm64/arm_encode/arm_encode.h"
#include "stock/essentials/bits/bits.h"

void code::arm_encode_word ( encode_output& out, uint32_t word ) {

	encode_value ( out, word, 4 );

}

uint32_t code::arm_encode_field ( int32_t reg ) {

	return static_cast < uint32_t > ( reg & 31 );

}

void code::arm_encode_symbol ( encode_output& out, uint8_t kind, int32_t symbol, int64_t addend ) {

	encode_fixup& made = out.fixups.emplace ( );

	made.offset = out.bytes.count ( );
	made.symbol = symbol;
	made.addend = addend;
	made.kind = kind;

}

void code::arm_encode_aim ( encode_output& out, uint8_t kind, int32_t label ) {

	encode_fixup& made = out.fixups.emplace ( );

	made.offset = out.bytes.count ( );
	made.label = label;
	made.short_jump = kind != ARM_ENCODE_BRANCH;
	made.kind = kind;

}

bool code::arm_encode_logical ( uint64_t value, uint8_t width, uint32_t& field ) {

	int32_t size = 64;

	if ( width < 8 )
		value = ( value & 0xFFFFFFFFull ) | value << 32;

	if ( value == 0 || value == ~0ull )
		return false;

	while ( size > 2 ) {

		int32_t half = size / 2;
		uint64_t mask = ( 1ull << half ) - 1;

		if ( ( value & mask ) != ( value >> half & mask ) )
			break;

		size = half;

	}

	uint64_t mask = size == 64 ? ~0ull : ( 1ull << size ) - 1;
	uint64_t part = value & mask;
	int32_t ones = stock::bit_count ( part );

	for ( int32_t turn = 0; turn < size; turn++ ) {

		uint64_t made = ones == 64 ? ~0ull : ( 1ull << ones ) - 1;
		uint64_t turned = turn == 0 ? made : ( made >> turn | made << ( size - turn ) ) & mask;

		if ( turned != part )
			continue;

		field = ( size == 64 ? 0x1000u : 0u ) | static_cast < uint32_t > ( turn ) << 6 | ( size == 64 ? 0u : static_cast < uint32_t > ( -size * 2 ) & 0x3Fu ) | static_cast < uint32_t > ( ones - 1 );

		return true;

	}

	return false;

}

int32_t code::arm_encode_steps ( uint64_t value, uint8_t width ) {

	uint32_t field = 0;
	int32_t zeros = 0;
	int32_t ones = 0;
	int32_t parts = width == 8 ? 4 : 2;

	for ( int32_t i = 0; i < parts; i++ ) {

		uint64_t part = value >> ( i * 16 ) & 0xFFFF;

		zeros += part == 0 ? 1 : 0;
		ones += part == 0xFFFF ? 1 : 0;

	}

	int32_t steps = parts - ( zeros > ones ? zeros : ones );

	return steps <= 1 || arm_encode_logical ( value, width, field ) ? 1 : steps;

}

void code::arm_encode_number ( encode_output& out, int32_t reg, uint64_t value, uint8_t width ) {

	uint32_t field = 0;
	uint32_t wide = width == 8 ? ARM_ENCODE_WIDE : 0;
	int32_t zeros = 0;
	int32_t ones = 0;
	int32_t parts = width == 8 ? 4 : 2;
	bool first = true;

	for ( int32_t i = 0; i < parts; i++ ) {

		uint64_t part = value >> ( i * 16 ) & 0xFFFF;

		zeros += part == 0 ? 1 : 0;
		ones += part == 0xFFFF ? 1 : 0;

	}

	if ( zeros < parts - 1 && ones < parts - 1 && arm_encode_logical ( value, width, field ) )
		return arm_encode_word ( out, ARM_ORR_NUMBER | wide | ARM_ENCODE_FIRST_ZERO | field << 10 | arm_encode_field ( reg ) );

	bool inverted = ones > zeros;
	uint64_t skipped = inverted ? 0xFFFF : 0;

	for ( int32_t i = 0; i < parts; i++ ) {

		uint64_t part = value >> ( i * 16 ) & 0xFFFF;

		if ( part == skipped && !( first && i == parts - 1 ) )
			continue;

		int32_t step = part == skipped ? 0 : i;
		uint32_t word = !first ? ARM_NUMBER_KEPT : inverted ? ARM_NUMBER_INVERTED : ARM_NUMBER_ZEROED;

		if ( first && inverted )
			part ^= 0xFFFF;

		arm_encode_word ( out, word | wide | static_cast < uint32_t > ( step ) << 21 | static_cast < uint32_t > ( part ) << 5 | arm_encode_field ( reg ) );
		first = false;

	}

}

bool code::arm_encode_is_sum ( int64_t value ) {

	return value >= 0 && ( value < 4096 || ( ( value & 4095 ) == 0 && value < 16777216 ) );

}

bool code::arm_encode_is_real ( uint64_t bits, uint8_t size, uint32_t& field ) {

	int32_t kept = size == 8 ? 48 : 19;
	uint64_t top = bits >> kept;

	if ( bits & ( ( 1ull << kept ) - 1 ) )
		return false;

	uint32_t repeats = static_cast < uint32_t > ( top >> 6 ) & ( size == 8 ? 0xFFu : 0x1Fu );
	uint32_t flipped = static_cast < uint32_t > ( top >> ( size == 8 ? 14 : 11 ) ) & 1u;

	if ( repeats != ( flipped ? 0u : size == 8 ? 0xFFu : 0x1Fu ) )
		return false;

	field = static_cast < uint32_t > ( bits >> ( size == 8 ? 63 : 31 ) & 1 ) << 7 | static_cast < uint32_t > ( top & 0x7F );

	return true;

}

void code::arm_encode_real ( encode_output& out, int32_t reg, uint64_t bits, uint8_t size ) {

	uint32_t field = 0;

	if ( bits == 0 )
		return arm_encode_word ( out, ARM_VZERO | arm_encode_field ( reg ) );

	if ( arm_encode_is_real ( bits, size, field ) )
		return arm_encode_word ( out, ARM_FNUMBER | ( size == 8 ? ARM_ENCODE_DOUBLE : 0u ) | field << 13 | arm_encode_field ( reg ) );

	arm_encode_number ( out, ARM_X16, bits, size );
	arm_encode_word ( out, ( size == 8 ? ARM_FTAKE_WIDE : ARM_FTAKE_SHORT ) | ARM_X16 << 5 | arm_encode_field ( reg ) );

}

void code::arm_encode_sum ( encode_output& out, int32_t to, int32_t from, int64_t offset, int32_t scratch ) {

	uint32_t registers = arm_encode_field ( from ) << 5 | arm_encode_field ( to );
	uint32_t word = ARM_ENCODE_WIDE | ( offset < 0 ? ARM_SUB_NUMBER : ARM_ADD_NUMBER );
	uint64_t size = offset < 0 ? 0 - static_cast < uint64_t > ( offset ) : static_cast < uint64_t > ( offset );

	if ( size < 4096 )
		return arm_encode_word ( out, word | static_cast < uint32_t > ( size ) << 10 | registers );

	if ( size < 16777216 ) {

		arm_encode_word ( out, word | 0x400000u | static_cast < uint32_t > ( size >> 12 ) << 10 | registers );

		if ( ( size & 4095 ) != 0 )
			arm_encode_word ( out, word | static_cast < uint32_t > ( size & 4095 ) << 10 | arm_encode_field ( to ) << 5 | arm_encode_field ( to ) );

		return;

	}

	arm_encode_number ( out, scratch, static_cast < uint64_t > ( offset ), 8 );
	arm_encode_word ( out, ARM_ENCODE_WIDE | ARM_ADD_EXTENDED | 3u << 13 | arm_encode_field ( scratch ) << 16 | registers );

}

int32_t code::arm_encode_log ( uint8_t size ) {

	return size == 16 ? 4 : size == 8 ? 3 : size == 4 ? 2 : size == 2 ? 1 : 0;

}

uint32_t code::arm_encode_access ( uint32_t word, uint8_t size, int32_t reg, int32_t base ) {

	uint32_t made = word | arm_encode_field ( base ) << 5 | arm_encode_field ( reg );

	if ( reg >= ARM_V0 )
		made |= ARM_LANE_REGISTER;

	return size == 16 ? made | 0x00800000u : made | static_cast < uint32_t > ( arm_encode_log ( size ) ) << 30;

}

bool code::arm_encode_reaches ( int64_t offset, uint8_t size ) {

	return ( offset >= -256 && offset < 256 ) || ( offset >= 0 && offset % size == 0 && offset / size < 4096 );

}

bool code::arm_encode_memory ( encode_output& out, uint32_t plain, uint32_t near, uint32_t indexed, uint8_t size, int32_t reg, const machine_operand& at ) {

	int64_t offset = at.value;
	int32_t base = at.reg;

	if ( at.symbol >= 0 && ( at.scale & ARM_ENCODE_SLOT ) != 0 ) {

		arm_encode_slot ( out, ARM_X16, at.symbol, false );
		base = ARM_X16;

		if ( !arm_encode_reaches ( offset, size ) ) {

			arm_encode_sum ( out, ARM_X16, ARM_X16, offset, ARM_X17 );
			offset = 0;

		}

	} else if ( at.symbol >= 0 ) {

		arm_encode_symbol ( out, ARM_ENCODE_PAGE, at.symbol, offset );
		arm_encode_word ( out, ARM_PAGE | ARM_X16 );

		if ( ( at.scale & ARM_ENCODE_SCALE ) >= size && offset % size == 0 ) {

			arm_encode_symbol ( out, ARM_ENCODE_PAGE_LOAD, at.symbol, offset );
			arm_encode_word ( out, arm_encode_access ( plain, size, reg, ARM_X16 ) );

			return true;

		}

		arm_encode_symbol ( out, ARM_ENCODE_PAGE_ADD, at.symbol, offset );
		arm_encode_word ( out, ARM_ENCODE_WIDE | ARM_ADD_NUMBER | ARM_X16 << 5 | ARM_X16 );
		base = ARM_X16;
		offset = 0;

	}

	if ( base < 0 )
		return false;

	if ( at.index >= 0 ) {

		int32_t scale = at.scale & ARM_ENCODE_SCALE;
		uint32_t extend = at.scale & ARM_ENCODE_SIGNED_INDEX ? 6 : at.scale & ARM_ENCODE_UNSIGNED_INDEX ? 2 : 3;

		if ( offset != 0 || ( scale != 1 && scale != size ) )
			return false;

		arm_encode_word ( out, arm_encode_access ( indexed, size, reg, base ) | arm_encode_field ( at.index ) << 16 | extend << 13 | ( scale > 1 ? 0x1000u : 0u ) );

		return true;

	}

	if ( offset >= 0 && offset % size == 0 && offset / size < 4096 ) {

		arm_encode_word ( out, arm_encode_access ( plain, size, reg, base ) | static_cast < uint32_t > ( offset / size ) << 10 );

		return true;

	}

	if ( offset >= -256 && offset < 256 ) {

		arm_encode_word ( out, arm_encode_access ( near, size, reg, base ) | static_cast < uint32_t > ( offset & 0x1FF ) << 12 );

		return true;

	}

	arm_encode_number ( out, ARM_X16, static_cast < uint64_t > ( offset ), 8 );
	arm_encode_word ( out, arm_encode_access ( indexed, size, reg, base ) | ARM_X16 << 16 | 3u << 13 );

	return true;

}

void code::arm_encode_slot ( encode_output& out, int32_t to, int32_t symbol, bool thread ) {

	arm_encode_symbol ( out, thread ? ARM_ENCODE_THREAD_PAGE : ARM_ENCODE_SLOT_PAGE, symbol, 0 );
	arm_encode_word ( out, ARM_PAGE | arm_encode_field ( to ) );
	arm_encode_symbol ( out, thread ? ARM_ENCODE_THREAD_SLOT : ARM_ENCODE_SLOT_LOAD, symbol, 0 );
	arm_encode_word ( out, arm_encode_access ( ARM_LOAD_NUMBER, 8, to, to ) );

}

bool code::arm_encode_address ( encode_output& out, int32_t to, const machine_operand& at ) {

	if ( at.symbol >= 0 && ( at.scale & ARM_ENCODE_SLOT ) != 0 ) {

		arm_encode_slot ( out, to, at.symbol, false );

		if ( at.value != 0 )
			arm_encode_sum ( out, to, to, at.value, ARM_X16 );

		return at.index < 0;

	}

	if ( at.symbol >= 0 ) {

		arm_encode_symbol ( out, ARM_ENCODE_PAGE, at.symbol, at.value );
		arm_encode_word ( out, ARM_PAGE | arm_encode_field ( to ) );
		arm_encode_symbol ( out, ARM_ENCODE_PAGE_ADD, at.symbol, at.value );
		arm_encode_word ( out, ARM_ENCODE_WIDE | ARM_ADD_NUMBER | arm_encode_field ( to ) << 5 | arm_encode_field ( to ) );

		return at.index < 0;

	}

	if ( at.reg < 0 )
		return false;

	if ( at.index < 0 ) {

		arm_encode_sum ( out, to, at.reg, at.value, ARM_X16 );

		return true;

	}

	uint32_t extend = at.scale & ARM_ENCODE_SIGNED_INDEX ? 6 : at.scale & ARM_ENCODE_UNSIGNED_INDEX ? 2 : 3;

	arm_encode_word ( out, ARM_ENCODE_WIDE | ARM_ADD_EXTENDED | arm_encode_field ( at.index ) << 16 | extend << 13 | static_cast < uint32_t > ( arm_encode_log ( at.scale & ARM_ENCODE_SCALE ) ) << 10 | arm_encode_field ( at.reg ) << 5 | arm_encode_field ( to ) );

	return at.value == 0;

}

void code::arm_encode_move ( encode_output& out, int32_t to, int32_t from, uint8_t size ) {

	bool into = to >= ARM_V0;
	bool given = from >= ARM_V0;

	if ( to == from )
		return;

	if ( into && given )
		return arm_encode_word ( out, ARM_VMOVE | arm_encode_field ( from ) << 16 | arm_encode_field ( from ) << 5 | arm_encode_field ( to ) );

	if ( into != given ) {

		uint32_t word = into ? ( size == 8 ? ARM_FTAKE_WIDE : ARM_FTAKE_SHORT ) : size == 8 ? ARM_FGIVE_WIDE : ARM_FGIVE_SHORT;

		return arm_encode_word ( out, word | arm_encode_field ( from ) << 5 | arm_encode_field ( to ) );

	}

	if ( to == ARM_SP || from == ARM_SP )
		return arm_encode_sum ( out, to, from, 0, ARM_X16 );

	arm_encode_word ( out, ARM_ENCODE_WIDE | ARM_ORR | arm_encode_field ( from ) << 16 | ARM_ENCODE_FIRST_ZERO | arm_encode_field ( to ) );

}

void code::arm_encode_form ( encode_output& out, const machine_instruction& one ) {

	uint32_t word = static_cast < uint32_t > ( one.target );

	if ( one.a.reg >= 0 )
		word |= arm_encode_field ( one.a.reg );

	if ( one.a.index >= 0 )
		word |= arm_encode_field ( one.a.index ) << 10;

	if ( one.b.reg >= 0 )
		word |= arm_encode_field ( one.b.reg ) << 5;

	if ( one.b.index >= 0 )
		word |= arm_encode_field ( one.b.index ) << 16;

	arm_encode_word ( out, word );

}

void code::arm_encode_atomic ( encode_output& out, const machine_instruction& one ) {

	uint32_t size = static_cast < uint32_t > ( arm_encode_log ( one.size ) ) << 30;
	uint32_t wide = one.size == 8 ? ARM_ENCODE_WIDE : 0;
	uint32_t at = arm_encode_field ( one.b.reg ) << 5;
	uint32_t given = one.b.index >= 0 ? arm_encode_field ( one.b.index ) : 31u;
	uint32_t before = one.a.index >= 0 ? arm_encode_field ( one.a.index ) : 31u;
	uint32_t into = arm_encode_field ( one.a.reg );
	bool compares = one.target == ARM_ENCODE_COMPARE;
	bool changes = one.target == ARM_ENCODE_CHANGE;
	int32_t back = compares ? 4 : changes ? 3 : 2;

	arm_encode_word ( out, ARM_LOAD_EXCLUSIVE | size | at | ARM_X16 );

	if ( compares ) {

		uint32_t extend = one.size == 1 ? 0u : one.size == 2 ? 1u : one.size == 4 ? 2u : 3u;

		arm_encode_word ( out, ARM_SUBS_EXTENDED | wide | before << 16 | extend << 13 | ARM_X16 << 5 | 31u );
		arm_encode_word ( out, ARM_BRANCH_IF | 3u << 5 | ARM_CC_NE );

	}

	if ( changes )
		arm_encode_word ( out, ARM_ADD | wide | given << 16 | ARM_X16 << 5 | ARM_X16 );

	arm_encode_word ( out, ARM_STORE_EXCLUSIVE | size | ARM_X17 << 16 | at | ( changes ? static_cast < uint32_t > ( ARM_X16 ) : given ) );
	arm_encode_word ( out, ARM_BRANCH_ZERO | 0x01000000u | ( static_cast < uint32_t > ( -back ) & 0x7FFFFu ) << 5 | ARM_X17 );

	if ( changes )
		arm_encode_word ( out, ARM_SUB | wide | given << 16 | ARM_X16 << 5 | into );
	else
		arm_encode_word ( out, ARM_ORR | wide | ARM_X16 << 16 | ARM_ENCODE_FIRST_ZERO | into );

}

void code::arm_encode_loop ( encode_output& out, bool copies ) {

	if ( copies ) {

		arm_encode_word ( out, 0xACC00000u | 2u << 15 | 31u << 10 | ARM_X10 << 5 | 30u );
		arm_encode_word ( out, 0xAC800000u | 2u << 15 | 31u << 10 | ARM_X9 << 5 | 30u );

	} else {

		arm_encode_word ( out, 0xAC800000u | 2u << 15 | 30u << 10 | ARM_X9 << 5 | 30u );

	}

	arm_encode_word ( out, ARM_ENCODE_WIDE | ARM_SUBS_NUMBER | 1u << 10 | ARM_X11 << 5 | ARM_X11 );
	arm_encode_word ( out, ARM_BRANCH_IF | ( static_cast < uint32_t > ( copies ? -3 : -2 ) & 0x7FFFFu ) << 5 | ARM_CC_NE );

}

void code::arm_encode_jump ( encode_output& out, const machine_instruction& one, bool short_jump ) {

	uint8_t condition = one.condition;

	if ( one.op == machine_op::JMP ) {

		arm_encode_aim ( out, ARM_ENCODE_BRANCH, one.target );

		return arm_encode_word ( out, ARM_BRANCH );

	}

	auto word = [ & ] ( uint32_t distance ) {

		uint32_t flipped = condition & 1u;
		uint32_t reg = arm_encode_field ( one.a.reg );

		if ( one.a.kind != machine_kind::REGISTER )
			return ARM_BRANCH_IF | distance << 5 | condition;

		if ( one.b.kind != machine_kind::IMMEDIATE )
			return ARM_BRANCH_ZERO | flipped << 24 | ( one.size == 8 ? ARM_ENCODE_WIDE : 0u ) | distance << 5 | reg;

		uint32_t bit = static_cast < uint32_t > ( one.b.value );

		return ARM_BRANCH_BIT | flipped << 24 | bit >> 5 << 31 | ( bit & 31 ) << 19 | distance << 5 | reg;

	};

	if ( short_jump ) {

		arm_encode_aim ( out, one.b.kind == machine_kind::IMMEDIATE ? ARM_ENCODE_BRANCH_TEST : ARM_ENCODE_BRANCH_SHORT, one.target );

		return arm_encode_word ( out, word ( 0 ) );

	}

	condition = machine_negate ( condition );
	arm_encode_word ( out, word ( 2 ) );
	arm_encode_aim ( out, ARM_ENCODE_BRANCH, one.target );
	arm_encode_word ( out, ARM_BRANCH );

}

bool code::arm_encode_one ( encode_output& out, const machine_instruction& one, bool short_jump ) {

	const machine_operand& a = one.a;
	const machine_operand& b = one.b;

	switch ( one.op ) {

		case machine_op::NOP:

			return true;

		case machine_op::COPY:

			arm_encode_move ( out, a.reg, b.reg, one.size );

			return true;

		case machine_op::JMP:
		case machine_op::JCC:

			arm_encode_jump ( out, one, short_jump );

			return true;

		case machine_op::CALL:

			if ( a.kind == machine_kind::REGISTER ) {

				arm_encode_word ( out, ARM_CALL_TO | arm_encode_field ( a.reg ) << 5 );

				return true;

			}

			arm_encode_symbol ( out, ARM_ENCODE_BRANCH, a.symbol, a.value );
			arm_encode_word ( out, ARM_BRANCH_LINK );

			return true;

		case machine_op::UD2:

			arm_encode_word ( out, ARM_BREAK | ( a.kind == machine_kind::IMMEDIATE ? 0xF003u : 1u ) << 5 );

			return true;

		case machine_op::PAUSE:

			arm_encode_word ( out, ARM_YIELD );

			return true;

		case machine_op::MFENCE:

			arm_encode_word ( out, ARM_BARRIER );

			return true;

		case machine_op::ARM_NUMBER:

			arm_encode_number ( out, a.reg, static_cast < uint64_t > ( b.value ), one.size );

			return true;

		case machine_op::ARM_REAL:

			arm_encode_real ( out, a.reg, static_cast < uint64_t > ( b.value ), one.size );

			return true;

		case machine_op::ARM_ADDRESS:

			return arm_encode_address ( out, a.reg, b );

		case machine_op::ARM_LOAD:

			return arm_encode_memory ( out, ARM_LOAD_NUMBER, ARM_LOAD_NEAR, ARM_LOAD_INDEXED, one.size, a.reg, b );

		case machine_op::ARM_LOAD_SIGNED: {

			uint32_t change = a.size == 8 ? 0x00C00000u : 0x00800000u;

			return arm_encode_memory ( out, ARM_LOAD_NUMBER ^ change, ARM_LOAD_NEAR ^ change, ARM_LOAD_INDEXED ^ change, one.size, a.reg, b );

		}

		case machine_op::ARM_STORE:

			return arm_encode_memory ( out, ARM_STORE_NUMBER, ARM_STORE_NEAR, ARM_STORE_INDEXED, one.size, b.reg >= 0 ? b.reg : 31, a );

		case machine_op::ARM_LOAD_FIRST:
		case machine_op::ARM_STORE_LAST: {

			bool loads = one.op == machine_op::ARM_LOAD_FIRST;
			int32_t reg = loads ? a.reg : b.reg >= 0 ? b.reg : 31;

			arm_encode_word ( out, ( loads ? ARM_LOAD_ACQUIRE : ARM_STORE_RELEASE ) | static_cast < uint32_t > ( arm_encode_log ( one.size ) ) << 30 | arm_encode_field ( loads ? b.reg : a.reg ) << 5 | arm_encode_field ( reg ) );

			return true;

		}

		case machine_op::ARM_FORM:
		case machine_op::ARM_FORM_KEEP:
		case machine_op::ARM_FORM_TAKES:

			arm_encode_form ( out, one );

			return true;

		case machine_op::ARM_ATOMIC:

			arm_encode_atomic ( out, one );

			return true;

		case machine_op::ARM_THREAD: {

			uint32_t reg = arm_encode_field ( a.reg );
			uint32_t block = b.kind == machine_kind::REGISTER ? arm_encode_field ( b.reg ) : reg;

			if ( b.kind != machine_kind::REGISTER )
				arm_encode_word ( out, ARM_THREAD_POINTER | reg );

			if ( b.kind == machine_kind::IMMEDIATE ) {

				arm_encode_slot ( out, ARM_X16, one.target, true );
				arm_encode_word ( out, ARM_ENCODE_WIDE | ARM_ADD | static_cast < uint32_t > ( ARM_X16 ) << 16 | reg << 5 | reg );

				return true;

			}

			arm_encode_symbol ( out, ARM_ENCODE_THREAD_HIGH, one.target, 0 );
			arm_encode_word ( out, ARM_ENCODE_WIDE | ARM_ADD_NUMBER | 0x400000u | block << 5 | reg );
			arm_encode_symbol ( out, ARM_ENCODE_THREAD_LOW, one.target, 0 );
			arm_encode_word ( out, ARM_ENCODE_WIDE | ARM_ADD_NUMBER | reg << 5 | reg );

			return true;

		}

		case machine_op::ARM_COPY_LOOP:
		case machine_op::ARM_ZERO_LOOP:

			arm_encode_loop ( out, one.op == machine_op::ARM_COPY_LOOP );

			return true;

		default:

			return false;

	}

}
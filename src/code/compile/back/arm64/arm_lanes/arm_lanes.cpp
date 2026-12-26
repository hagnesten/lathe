#include "code/compile/back/arm64/arm_lanes/arm_lanes.h"

void code::arm_lanes_keep ( select_state& s, uint32_t word, int32_t made, int32_t left, int32_t right ) {

	machine_operand given = machine_register ( left, 8 );

	given.index = right;
	select_emit ( s, machine_op::ARM_FORM_KEEP, 8, machine_register ( made, 8 ), given ).target = static_cast < int32_t > ( word );

}

void code::arm_lanes_run ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];
	int32_t made = select_vreg ( s, value );
	int32_t left = one.a >= 0 ? arm_select_register ( s, one.a ) : -1;
	int32_t right = one.b >= 0 ? arm_select_register ( s, one.b ) : -1;
	uint32_t word = 0;

	if ( one.number & IR_LANES_KEPT ) {

		int32_t kept = machine_new_register ( *s.into, select_kind ( one.type ) );

		arm_select_copy ( s, kept, arm_select_register ( s, one.c ), 16 );
		arm_lanes_keep ( s, static_cast < uint32_t > ( one.number ), kept, left, right );
		arm_select_copy ( s, made, kept, 16 );

		return;

	}

	if ( one.number & IR_LANES_DIRECT ) {

		arm_select_form ( s, static_cast < uint32_t > ( one.number ), made, left, right );

		return;

	}

	uint32_t form = static_cast < uint32_t > ( one.number );
	uint32_t byte = static_cast < uint32_t > ( one.number >> IR_LANES_BYTE_AT ) & 0xFFu;
	uint32_t whole = one.type == ir_type::V128 ? ARM_LANES_WHOLE : 0;
	bool doubles = ( form & IR_LANES_F2 ) == IR_LANES_66;

	switch ( form & IR_LANES_OPCODE ) {

		case 0x70:

			if ( whole == 0 )
				arm_select_form ( s, ARM_LANES_SECOND, made, left, right );
			else
				arm_lanes_shuffle ( s, false, byte, made, left, left );

			return;

		case 0xC6:

			arm_lanes_shuffle ( s, doubles, byte, made, left, right );

			return;

		case 0xC2:

			arm_lanes_order ( s, doubles ? ARM_LANES_WHOLE | ARM_LANES_DOUBLES : ARM_LANES_WHOLE, byte, made, left, right );

			return;

		case 0x6E:

			arm_select_form ( s, select_size ( s.from->values [ one.a ].type ) == 8 ? ARM_LANES_FROM_LONG : ARM_LANES_FROM_INT, made, left );

			return;

		case 0x7E:

			arm_select_form ( s, ARM_LANES_LOW_DOUBLE, made, left );

			return;

		case 0x5D:
		case 0x5F: {

			bool least = ( form & IR_LANES_OPCODE ) == 0x5D;
			int32_t mask = machine_new_register ( *s.into, MACHINE_SCALAR );

			arm_select_form ( s, ARM_LANES_FMORE | whole | ( whole != 0 && doubles ? ARM_LANES_DOUBLES : 0 ), mask, least ? right : left, least ? left : right );
			arm_lanes_keep ( s, ARM_LANES_CHOOSE | whole, mask, left, right );
			arm_select_copy ( s, made, mask, 16 );

			return;

		}

		default:

			word = arm_lanes_word ( form ) | whole;

			break;

	}

	arm_select_form ( s, word, made, left, right );

}

uint32_t code::arm_lanes_word ( uint32_t form ) {

	uint32_t code = form & IR_LANES_OPCODE;
	uint32_t doubles = ( form & IR_LANES_F2 ) == IR_LANES_66 ? ARM_LANES_DOUBLES : 0;
	uint32_t low = ( code & 3u ) << ARM_LANES_SIZE_AT;

	switch ( code ) {

		case 0x58: return ARM_LANES_FADD | doubles;
		case 0x5C: return ARM_LANES_FSUB | doubles;
		case 0x59: return ARM_LANES_FMUL | doubles;
		case 0x5E: return ARM_LANES_FDIV | doubles;
		case 0x51: return ARM_LANES_FROOT | doubles;
		case 0x57:
		case 0xEF: return ARM_LANES_FLIP;
		case 0xDB: return ARM_LANES_AND;
		case 0xEB: return ARM_LANES_OR;
		case 0x5B: return ( form & IR_LANES_F2 ) == 0 ? ARM_LANES_FROM_INTEGERS : ARM_LANES_TO_INTEGERS;
		case 0x14: return ARM_LANES_JOIN | ( doubles != 0 ? 3u : 2u ) << ARM_LANES_SIZE_AT;
		case 0x15: return ARM_LANES_JOIN_HIGH | ( doubles != 0 ? 3u : 2u ) << ARM_LANES_SIZE_AT;
		case 0x60:
		case 0x61:
		case 0x62: return ARM_LANES_JOIN | low;
		case 0x6C: return ARM_LANES_JOIN | 3u << ARM_LANES_SIZE_AT;
		case 0x68:
		case 0x69:
		case 0x6A: return ARM_LANES_JOIN_HIGH | low;
		case 0x6D: return ARM_LANES_JOIN_HIGH | 3u << ARM_LANES_SIZE_AT;
		case 0x64:
		case 0x65:
		case 0x66: return ARM_LANES_MORE | low;
		case 0x74:
		case 0x75:
		case 0x76: return ARM_LANES_SAME | low;
		case 0xFC:
		case 0xFD:
		case 0xFE: return ARM_LANES_ADD | low;
		case 0xD4: return ARM_LANES_ADD | 3u << ARM_LANES_SIZE_AT;
		case 0xF8:
		case 0xF9:
		case 0xFA:
		case 0xFB: return ARM_LANES_SUB | low;
		default: return ARM_LANES_MUL | 1u << ARM_LANES_SIZE_AT;

	}

}

void code::arm_lanes_shuffle ( select_state& s, bool doubles, uint32_t byte, int32_t made, int32_t left, int32_t right ) {

	int32_t count = doubles ? 2 : 4;
	int32_t bits = doubles ? 1 : 2;
	uint32_t size = doubles ? 8u : 4u;
	uint32_t first = byte & ( doubles ? 1u : 3u );
	int32_t kept = machine_new_register ( *s.into, MACHINE_LANES );

	arm_select_form ( s, ARM_LANES_SPREAD | ( first * 2 + 1 ) * size << 16, kept, left );

	for ( int32_t i = 1; i < count; i++ ) {

		uint32_t lane = byte >> ( i * bits ) & ( doubles ? 1u : 3u );
		bool low = i < count / 2;

		if ( lane != first || ( !low && left != right ) )
			arm_lanes_keep ( s, ARM_LANES_PUT | ( static_cast < uint32_t > ( i ) * 2 + 1 ) * size << 16 | lane * size << 11, kept, low ? left : right, -1 );

	}

	arm_select_copy ( s, made, kept, 16 );

}

void code::arm_lanes_order ( select_state& s, uint32_t form, uint32_t byte, int32_t made, int32_t left, int32_t right ) {

	const uint32_t words [ 3 ] = { ARM_LANES_FSAME, ARM_LANES_FMORE, ARM_LANES_FREACH };
	uint32_t kind = byte & 3u;
	int32_t held = byte < 4 ? made : machine_new_register ( *s.into, MACHINE_LANES );

	arm_select_form ( s, words [ kind ] | form, held, kind == 0 ? left : right, kind == 0 ? right : left );

	if ( byte >= 4 )
		arm_select_form ( s, ARM_LANES_NOT | ARM_LANES_WHOLE, made, held );

}
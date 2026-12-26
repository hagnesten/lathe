#include "code/compile/back/x64/x64_encode/x64_encode.h"

int32_t code::x64_encode_number ( int32_t reg ) {

	return reg >= MACHINE_XMM0 ? reg - MACHINE_XMM0 : reg;

}

bool code::x64_encode_rex ( encode_output& out, bool wide, int32_t reg_field, const machine_operand& rm, bool byte_operands ) {

	uint8_t rex = 0x40;
	bool force = byte_operands && reg_field >= 4 && reg_field <= 7;

	if ( wide )
		rex |= 0x08;

	if ( reg_field & 8 )
		rex |= 0x04;

	if ( rm.kind == machine_kind::REGISTER ) {

		int32_t number = x64_encode_number ( rm.reg );

		if ( number < 0 || number > 15 )
			return false;

		if ( number & 8 )
			rex |= 0x01;

		if ( byte_operands && number >= 4 && number <= 7 && !machine_is_float_register ( rm.reg ) )
			force = true;

	} else if ( rm.kind == machine_kind::MEMORY ) {

		if ( rm.index >= 0 && ( rm.index & 8 ) )
			rex |= 0x02;

		if ( rm.reg >= 0 && ( rm.reg & 8 ) )
			rex |= 0x01;

	}

	if ( rex != 0x40 || force )
		encode_byte ( out, rex );

	return true;

}

bool code::x64_encode_rm ( encode_output& out, int32_t reg_field, const machine_operand& rm, int32_t trailing ) {

	uint8_t reg = static_cast < uint8_t > ( ( reg_field & 7 ) << 3 );

	if ( rm.kind == machine_kind::REGISTER ) {

		encode_byte ( out, static_cast < uint8_t > ( 0xC0 | reg | ( x64_encode_number ( rm.reg ) & 7 ) ) );

		return true;

	}

	if ( rm.kind != machine_kind::MEMORY || rm.slot >= 0 || rm.incoming != MACHINE_NOT_INCOMING )
		return false;

	if ( rm.symbol >= 0 ) {

		encode_fixup fixup;

		encode_byte ( out, static_cast < uint8_t > ( 0x05 | reg ) );
		fixup.offset = out.bytes.count ( );
		fixup.symbol = rm.symbol;
		fixup.addend = rm.value - trailing;
		out.fixups.push ( fixup );
		encode_value ( out, 0, 4 );

		return true;

	}

	int32_t base = rm.reg;
	int32_t index = rm.index;
	int64_t displacement = rm.value;

	if ( index == MACHINE_RSP || base > 15 || index > MACHINE_XMM15 || !machine_fits_32 ( displacement ) )
		return false;

	uint8_t scale = rm.scale == 8 ? 3 : rm.scale == 4 ? 2 : rm.scale == 2 ? 1 : 0;

	if ( base < 0 ) {

		encode_byte ( out, static_cast < uint8_t > ( 0x04 | reg ) );
		encode_byte ( out, static_cast < uint8_t > ( ( scale << 6 ) | ( ( index >= 0 ? index & 7 : 4 ) << 3 ) | 5 ) );
		encode_value ( out, displacement, 4 );

		return true;

	}

	uint8_t mod = 2;

	if ( displacement == 0 && ( base & 7 ) != 5 )
		mod = 0;
	else if ( displacement >= -128 && displacement <= 127 )
		mod = 1;

	if ( index >= 0 || ( base & 7 ) == 4 ) {

		encode_byte ( out, static_cast < uint8_t > ( ( mod << 6 ) | reg | 4 ) );
		encode_byte ( out, static_cast < uint8_t > ( ( scale << 6 ) | ( ( index >= 0 ? index & 7 : 4 ) << 3 ) | ( base & 7 ) ) );

	} else {

		encode_byte ( out, static_cast < uint8_t > ( ( mod << 6 ) | reg | ( base & 7 ) ) );

	}

	if ( mod == 1 )
		encode_value ( out, displacement, 1 );
	else if ( mod == 2 )
		encode_value ( out, displacement, 4 );

	return true;

}

bool code::x64_encode_form ( encode_output& out, uint8_t prefix, bool wide, const uint8_t* opcode, int32_t opcode_size, int32_t reg_field, const machine_operand& rm, bool byte_operands, int32_t trailing ) {

	if ( prefix != 0 )
		encode_byte ( out, prefix );

	if ( !x64_encode_rex ( out, wide, reg_field, rm, byte_operands ) )
		return false;

	for ( int32_t i = 0; i < opcode_size; i++ )
		encode_byte ( out, opcode [ i ] );

	return x64_encode_rm ( out, reg_field, rm, trailing );

}

bool code::x64_encode_move ( encode_output& out, const machine_instruction& one ) {

	const machine_operand& to = one.a;
	const machine_operand& from = one.b;
	uint8_t prefix = one.size == 2 ? 0x66 : 0;
	bool wide = one.size == 8;
	bool bytes = one.size == 1;

	if ( from.kind == machine_kind::REGISTER && ( to.kind == machine_kind::REGISTER || to.kind == machine_kind::MEMORY ) ) {

		uint8_t opcode = bytes ? 0x88 : 0x89;

		return x64_encode_form ( out, prefix, wide, &opcode, 1, x64_encode_number ( from.reg ), to, bytes, 0 );

	}

	if ( to.kind == machine_kind::REGISTER && from.kind == machine_kind::MEMORY ) {

		uint8_t opcode = bytes ? 0x8A : 0x8B;

		return x64_encode_form ( out, prefix, wide, &opcode, 1, x64_encode_number ( to.reg ), from, bytes, 0 );

	}

	if ( from.kind != machine_kind::IMMEDIATE )
		return false;

	int64_t value = from.value;

	if ( to.kind == machine_kind::REGISTER ) {

		int32_t number = x64_encode_number ( to.reg );

		if ( number < 0 || number > 15 || machine_is_float_register ( to.reg ) )
			return false;

		if ( one.size == 8 && !( value >= 0 && value <= 0xFFFFFFFFll ) && machine_fits_32 ( value ) ) {

			uint8_t opcode = 0xC7;

			if ( !x64_encode_form ( out, 0, true, &opcode, 1, 0, to, false, 4 ) )
				return false;

			encode_value ( out, value, 4 );

			return true;

		}

		bool full = one.size == 8 && !( value >= 0 && value <= 0xFFFFFFFFll );

		if ( prefix )
			encode_byte ( out, prefix );

		uint8_t rex = static_cast < uint8_t > ( 0x40 | ( full ? 0x08 : 0 ) | ( number & 8 ? 0x01 : 0 ) );

		if ( rex != 0x40 || ( bytes && number >= 4 && number <= 7 ) )
			encode_byte ( out, rex );

		encode_byte ( out, static_cast < uint8_t > ( ( bytes ? 0xB0 : 0xB8 ) + ( number & 7 ) ) );
		encode_value ( out, value, full ? 8 : bytes ? 1 : one.size == 2 ? 2 : 4 );

		return true;

	}

	if ( to.kind != machine_kind::MEMORY )
		return false;

	if ( one.size == 8 && !machine_fits_32 ( value ) )
		return false;

	int32_t immediate = bytes ? 1 : one.size == 2 ? 2 : 4;
	uint8_t opcode = bytes ? 0xC6 : 0xC7;

	if ( !x64_encode_form ( out, prefix, wide, &opcode, 1, 0, to, false, immediate ) )
		return false;

	encode_value ( out, value, immediate );

	return true;

}

bool code::x64_encode_alu ( encode_output& out, int32_t group, const machine_instruction& one ) {

	uint8_t prefix = one.size == 2 ? 0x66 : 0;
	bool wide = one.size == 8;
	bool bytes = one.size == 1;
	const machine_operand& a = one.a;
	const machine_operand& b = one.b;

	if ( b.kind == machine_kind::REGISTER && ( a.kind == machine_kind::REGISTER || a.kind == machine_kind::MEMORY ) ) {

		uint8_t opcode = static_cast < uint8_t > ( group * 8 + ( bytes ? 0 : 1 ) );

		return x64_encode_form ( out, prefix, wide, &opcode, 1, x64_encode_number ( b.reg ), a, bytes, 0 );

	}

	if ( a.kind == machine_kind::REGISTER && b.kind == machine_kind::MEMORY ) {

		uint8_t opcode = static_cast < uint8_t > ( group * 8 + ( bytes ? 2 : 3 ) );

		return x64_encode_form ( out, prefix, wide, &opcode, 1, x64_encode_number ( a.reg ), b, bytes, 0 );

	}

	if ( b.kind != machine_kind::IMMEDIATE || !machine_fits_32 ( b.value ) )
		return false;

	if ( bytes ) {

		uint8_t opcode = 0x80;

		if ( !x64_encode_form ( out, 0, false, &opcode, 1, group, a, true, 1 ) )
			return false;

		encode_value ( out, b.value, 1 );

		return true;

	}

	if ( b.value >= -128 && b.value <= 127 ) {

		uint8_t opcode = 0x83;

		if ( !x64_encode_form ( out, prefix, wide, &opcode, 1, group, a, false, 1 ) )
			return false;

		encode_value ( out, b.value, 1 );

		return true;

	}

	uint8_t opcode = 0x81;
	int32_t immediate = one.size == 2 ? 2 : 4;

	if ( !x64_encode_form ( out, prefix, wide, &opcode, 1, group, a, false, immediate ) )
		return false;

	encode_value ( out, b.value, immediate );

	return true;

}

bool code::x64_encode_sse ( encode_output& out, uint8_t prefix, uint8_t opcode, bool wide, const machine_operand& reg, const machine_operand& rm ) {

	uint8_t bytes [ 2 ] = { 0x0F, opcode };

	if ( reg.kind != machine_kind::REGISTER )
		return false;

	return x64_encode_form ( out, prefix, wide, bytes, 2, x64_encode_number ( reg.reg ), rm, false, 0 );

}

bool code::x64_encode_lanes ( encode_output& out, const machine_instruction& one ) {

	const uint8_t prefixes [ 4 ] = { 0, 0x66, 0xF3, 0xF2 };
	int32_t form = one.target;
	uint8_t opcode [ 2 ] = { 0x0F, static_cast < uint8_t > ( form & IR_LANES_OPCODE ) };
	bool swapped = ( form & ( IR_LANES_STORED | IR_LANES_GROUP ) ) != 0;
	int32_t field = form & IR_LANES_GROUP ? form >> IR_LANES_GROUP_AT : x64_encode_number ( form & IR_LANES_STORED ? one.b.reg : one.a.reg );
	bool byte = ( form & IR_LANES_BYTE ) != 0;

	if ( !x64_encode_form ( out, prefixes [ ( form >> 8 ) & 3 ], ( form & IR_LANES_WIDE ) != 0, opcode, 2, field, swapped ? one.a : one.b, false, byte ? 1 : 0 ) )
		return false;

	if ( byte )
		encode_byte ( out, one.condition );

	return true;

}

bool code::x64_encode_one ( encode_output& out, const machine_instruction& one, bool short_jump ) {

	const machine_operand& a = one.a;
	const machine_operand& b = one.b;
	uint8_t prefix = one.size == 2 ? 0x66 : 0;
	bool wide = one.size == 8;
	bool bytes = one.size == 1;

	switch ( one.op ) {

		case machine_op::NOP:

			return true;

		case machine_op::MOV:

			return x64_encode_move ( out, one );

		case machine_op::COPY: {

			if ( a.kind == machine_kind::REGISTER && b.kind == machine_kind::REGISTER && a.reg == b.reg )
				return true;

			if ( machine_is_float_register ( a.reg ) || machine_is_float_register ( b.reg ) )
				return x64_encode_sse ( out, 0, 0x28, false, a, b );

			machine_instruction copy = one;

			copy.op = machine_op::MOV;
			copy.size = one.size < 4 ? 4 : one.size;

			return x64_encode_move ( out, copy );

		}

		case machine_op::MOVZX:
		case machine_op::MOVSX: {

			if ( a.kind != machine_kind::REGISTER )
				return false;

			if ( one.op == machine_op::MOVSX && b.size == 4 ) {

				uint8_t opcode = 0x63;

				return x64_encode_form ( out, 0, true, &opcode, 1, x64_encode_number ( a.reg ), b, false, 0 );

			}

			uint8_t opcode [ 2 ] = { 0x0F, static_cast < uint8_t > ( one.op == machine_op::MOVZX ? ( b.size == 1 ? 0xB6 : 0xB7 ) : ( b.size == 1 ? 0xBE : 0xBF ) ) };

			if ( b.size != 1 && b.size != 2 )
				return false;

			return x64_encode_form ( out, 0, wide, opcode, 2, x64_encode_number ( a.reg ), b, b.size == 1, 0 );

		}

		case machine_op::LEA: {

			uint8_t opcode = 0x8D;

			if ( a.kind != machine_kind::REGISTER || b.kind != machine_kind::MEMORY )
				return false;

			return x64_encode_form ( out, 0, wide, &opcode, 1, x64_encode_number ( a.reg ), b, false, 0 );

		}

		case machine_op::ADD: return x64_encode_alu ( out, 0, one );
		case machine_op::OR: return x64_encode_alu ( out, 1, one );
		case machine_op::AND: return x64_encode_alu ( out, 4, one );
		case machine_op::SUB: return x64_encode_alu ( out, 5, one );
		case machine_op::XOR: return x64_encode_alu ( out, 6, one );
		case machine_op::CMP: return x64_encode_alu ( out, 7, one );

		case machine_op::TEST: {

			if ( b.kind == machine_kind::REGISTER ) {

				uint8_t opcode = bytes ? 0x84 : 0x85;

				return x64_encode_form ( out, prefix, wide, &opcode, 1, x64_encode_number ( b.reg ), a, bytes, 0 );

			}

			if ( b.kind != machine_kind::IMMEDIATE )
				return false;

			uint8_t opcode = bytes ? 0xF6 : 0xF7;
			int32_t immediate = bytes ? 1 : one.size == 2 ? 2 : 4;

			if ( !x64_encode_form ( out, prefix, wide, &opcode, 1, 0, a, bytes, immediate ) )
				return false;

			encode_value ( out, b.value, immediate );

			return true;

		}

		case machine_op::IMUL: {

			uint8_t opcode [ 2 ] = { 0x0F, 0xAF };

			if ( a.kind != machine_kind::REGISTER )
				return false;

			return x64_encode_form ( out, prefix, wide, opcode, 2, x64_encode_number ( a.reg ), b, false, 0 );

		}

		case machine_op::IMUL3: {

			bool small = one.target >= -128 && one.target <= 127;
			uint8_t opcode = small ? 0x6B : 0x69;

			if ( a.kind != machine_kind::REGISTER )
				return false;

			if ( !x64_encode_form ( out, prefix, wide, &opcode, 1, x64_encode_number ( a.reg ), b, false, small ? 1 : 4 ) )
				return false;

			encode_value ( out, one.target, small ? 1 : 4 );

			return true;

		}

		case machine_op::NEG:
		case machine_op::NOT: {

			uint8_t opcode = bytes ? 0xF6 : 0xF7;

			return x64_encode_form ( out, prefix, wide, &opcode, 1, one.op == machine_op::NEG ? 3 : 2, a, bytes, 0 );

		}

		case machine_op::SHL:
		case machine_op::SHR:
		case machine_op::SAR: {

			int32_t group = one.op == machine_op::SHL ? 4 : one.op == machine_op::SHR ? 5 : 7;

			if ( b.kind == machine_kind::IMMEDIATE ) {

				if ( b.value == 1 ) {

					uint8_t opcode = bytes ? 0xD0 : 0xD1;

					return x64_encode_form ( out, prefix, wide, &opcode, 1, group, a, bytes, 0 );

				}

				uint8_t opcode = bytes ? 0xC0 : 0xC1;

				if ( !x64_encode_form ( out, prefix, wide, &opcode, 1, group, a, bytes, 1 ) )
					return false;

				encode_value ( out, b.value, 1 );

				return true;

			}

			if ( b.kind != machine_kind::REGISTER || b.reg != MACHINE_RCX )
				return false;

			uint8_t opcode = bytes ? 0xD2 : 0xD3;

			return x64_encode_form ( out, prefix, wide, &opcode, 1, group, a, bytes, 0 );

		}

		case machine_op::EXTEND_AX:

			if ( wide )
				encode_byte ( out, 0x48 );

			encode_byte ( out, 0x99 );

			return true;

		case machine_op::IDIV:
		case machine_op::DIV: {

			uint8_t opcode = bytes ? 0xF6 : 0xF7;

			return x64_encode_form ( out, prefix, wide, &opcode, 1, one.op == machine_op::IDIV ? 7 : 6, a, bytes, 0 );

		}

		case machine_op::MUL_WIDE:
		case machine_op::IMUL_WIDE: {

			uint8_t opcode = 0xF7;

			return x64_encode_form ( out, 0, wide, &opcode, 1, one.op == machine_op::IMUL_WIDE ? 5 : 4, a, false, 0 );

		}

		case machine_op::BSR:
		case machine_op::BSF: {

			uint8_t opcode [ 2 ] = { 0x0F, static_cast < uint8_t > ( one.op == machine_op::BSR ? 0xBD : 0xBC ) };

			if ( a.kind != machine_kind::REGISTER )
				return false;

			return x64_encode_form ( out, 0, wide, opcode, 2, x64_encode_number ( a.reg ), b, false, 0 );

		}

		case machine_op::BSWAP: {

			if ( a.kind != machine_kind::REGISTER || machine_is_float_register ( a.reg ) )
				return false;

			int32_t number = x64_encode_number ( a.reg );
			uint8_t rex = static_cast < uint8_t > ( 0x40 | ( wide ? 0x08 : 0x00 ) | ( number >= 8 ? 0x01 : 0x00 ) );

			if ( rex != 0x40 )
				encode_byte ( out, rex );

			encode_byte ( out, 0x0F );
			encode_byte ( out, static_cast < uint8_t > ( 0xC8 + ( number & 7 ) ) );

			return true;

		}

		case machine_op::SETCC: {

			uint8_t opcode [ 2 ] = { 0x0F, static_cast < uint8_t > ( 0x90 + ( one.condition & 15 ) ) };

			return x64_encode_form ( out, 0, false, opcode, 2, 0, a, true, 0 );

		}

		case machine_op::CMOV: {

			uint8_t opcode [ 2 ] = { 0x0F, static_cast < uint8_t > ( 0x40 + ( one.condition & 15 ) ) };

			if ( a.kind != machine_kind::REGISTER )
				return false;

			return x64_encode_form ( out, prefix, wide, opcode, 2, x64_encode_number ( a.reg ), b, false, 0 );

		}

		case machine_op::JCC:
		case machine_op::JMP: {

			encode_fixup fixup;

			if ( one.op == machine_op::JCC ) {

				if ( short_jump ) {

					encode_byte ( out, static_cast < uint8_t > ( 0x70 + ( one.condition & 15 ) ) );

				} else {

					encode_byte ( out, 0x0F );
					encode_byte ( out, static_cast < uint8_t > ( 0x80 + ( one.condition & 15 ) ) );

				}

			} else {

				encode_byte ( out, short_jump ? 0xEB : 0xE9 );

			}

			fixup.offset = out.bytes.count ( );
			fixup.label = one.target;
			fixup.short_jump = short_jump;
			out.fixups.push ( fixup );
			encode_value ( out, 0, short_jump ? 1 : 4 );

			return true;

		}

		case machine_op::CALL: {

			if ( one.condition == 1 ) {

				encode_fixup fixup;

				encode_byte ( out, 0xE8 );
				fixup.offset = out.bytes.count ( );
				fixup.symbol = a.symbol;
				fixup.addend = 0;
				out.fixups.push ( fixup );
				encode_value ( out, 0, 4 );

				return true;

			}

			uint8_t opcode = 0xFF;

			return x64_encode_form ( out, 0, false, &opcode, 1, 2, a, false, 0 );

		}

		case machine_op::RET:

			encode_byte ( out, 0xC3 );

			return true;

		case machine_op::PUSH:
		case machine_op::POP: {

			if ( a.kind != machine_kind::REGISTER || a.reg > 15 )
				return false;

			if ( a.reg & 8 )
				encode_byte ( out, 0x41 );

			encode_byte ( out, static_cast < uint8_t > ( ( one.op == machine_op::PUSH ? 0x50 : 0x58 ) + ( a.reg & 7 ) ) );

			return true;

		}

		case machine_op::MOVSS:
		case machine_op::MOVSD: {

			uint8_t mandatory = one.op == machine_op::MOVSS ? 0xF3 : 0xF2;

			if ( a.kind == machine_kind::MEMORY )
				return x64_encode_sse ( out, mandatory, 0x11, false, b, a );

			return x64_encode_sse ( out, mandatory, 0x10, false, a, b );

		}

		case machine_op::MOVAPS:

			if ( a.kind == machine_kind::MEMORY )
				return x64_encode_sse ( out, 0, 0x29, false, b, a );

			return x64_encode_sse ( out, 0, 0x28, false, a, b );

		case machine_op::MOVUPS:

			if ( a.kind == machine_kind::MEMORY )
				return x64_encode_sse ( out, 0, 0x11, false, b, a );

			return x64_encode_sse ( out, 0, 0x10, false, a, b );

		case machine_op::LANES: return x64_encode_lanes ( out, one );

		case machine_op::ADDSS: return x64_encode_sse ( out, 0xF3, 0x58, false, a, b );
		case machine_op::MULSS: return x64_encode_sse ( out, 0xF3, 0x59, false, a, b );
		case machine_op::SUBSS: return x64_encode_sse ( out, 0xF3, 0x5C, false, a, b );
		case machine_op::DIVSS: return x64_encode_sse ( out, 0xF3, 0x5E, false, a, b );
		case machine_op::SQRTSS: return x64_encode_sse ( out, 0xF3, 0x51, false, a, b );
		case machine_op::ADDSD: return x64_encode_sse ( out, 0xF2, 0x58, false, a, b );
		case machine_op::MULSD: return x64_encode_sse ( out, 0xF2, 0x59, false, a, b );
		case machine_op::SUBSD: return x64_encode_sse ( out, 0xF2, 0x5C, false, a, b );
		case machine_op::DIVSD: return x64_encode_sse ( out, 0xF2, 0x5E, false, a, b );
		case machine_op::SQRTSD: return x64_encode_sse ( out, 0xF2, 0x51, false, a, b );
		case machine_op::MINSS: return x64_encode_sse ( out, 0xF3, 0x5D, false, a, b );
		case machine_op::MAXSS: return x64_encode_sse ( out, 0xF3, 0x5F, false, a, b );
		case machine_op::MINSD: return x64_encode_sse ( out, 0xF2, 0x5D, false, a, b );
		case machine_op::MAXSD: return x64_encode_sse ( out, 0xF2, 0x5F, false, a, b );
		case machine_op::UCOMISS: return x64_encode_sse ( out, 0, 0x2E, false, a, b );
		case machine_op::UCOMISD: return x64_encode_sse ( out, 0x66, 0x2E, false, a, b );
		case machine_op::CVTSI2SS: return x64_encode_sse ( out, 0xF3, 0x2A, b.size == 8, a, b );
		case machine_op::CVTSI2SD: return x64_encode_sse ( out, 0xF2, 0x2A, b.size == 8, a, b );
		case machine_op::CVTTSS2SI: return x64_encode_sse ( out, 0xF3, 0x2C, a.size == 8, a, b );
		case machine_op::CVTTSD2SI: return x64_encode_sse ( out, 0xF2, 0x2C, a.size == 8, a, b );
		case machine_op::CVTSS2SD: return x64_encode_sse ( out, 0xF3, 0x5A, false, a, b );
		case machine_op::CVTSD2SS: return x64_encode_sse ( out, 0xF2, 0x5A, false, a, b );
		case machine_op::XORPS: return x64_encode_sse ( out, 0, 0x57, false, a, b );
		case machine_op::ANDPS: return x64_encode_sse ( out, 0, 0x54, false, a, b );

		case machine_op::MOVD:

			if ( machine_is_float_register ( a.reg ) && a.kind == machine_kind::REGISTER )
				return x64_encode_sse ( out, 0x66, 0x6E, one.size == 8, a, b );

			return x64_encode_sse ( out, 0x66, 0x7E, one.size == 8, b, a );

		case machine_op::UD2:

			if ( a.kind == machine_kind::IMMEDIATE ) {

				encode_byte ( out, 0xB9 );

				for ( int32_t k = 0; k < 4; k++ )
					encode_byte ( out, static_cast < uint8_t > ( ( static_cast < uint64_t > ( a.value ) >> ( k * 8 ) ) & 0xFF ) );

				encode_byte ( out, 0xCD );
				encode_byte ( out, 0x29 );

				return true;

			}

			encode_byte ( out, 0x0F );
			encode_byte ( out, 0x0B );

			return true;

		case machine_op::REP_MOVSB:

			encode_byte ( out, 0xF3 );
			encode_byte ( out, 0xA4 );

			return true;

		case machine_op::REP_STOSB:

			encode_byte ( out, 0xF3 );
			encode_byte ( out, 0xAA );

			return true;

		case machine_op::CMPXCHG:
		case machine_op::XADD: {

			uint8_t opcode [ 2 ] = { 0x0F, static_cast < uint8_t > ( one.op == machine_op::CMPXCHG ? ( bytes ? 0xB0 : 0xB1 ) : ( bytes ? 0xC0 : 0xC1 ) ) };

			if ( a.kind != machine_kind::REGISTER || b.kind != machine_kind::MEMORY || machine_is_float_register ( a.reg ) )
				return false;

			encode_byte ( out, 0xF0 );

			return x64_encode_form ( out, prefix, wide, opcode, 2, x64_encode_number ( a.reg ), b, bytes, 0 );

		}

		case machine_op::XCHG: {

			uint8_t opcode = bytes ? 0x86 : 0x87;

			if ( a.kind != machine_kind::REGISTER || b.kind != machine_kind::MEMORY || machine_is_float_register ( a.reg ) )
				return false;

			return x64_encode_form ( out, prefix, wide, &opcode, 1, x64_encode_number ( a.reg ), b, bytes, 0 );

		}

		case machine_op::PAUSE:

			encode_byte ( out, 0xF3 );
			encode_byte ( out, 0x90 );

			return true;

		case machine_op::MFENCE:

			encode_byte ( out, 0x0F );
			encode_byte ( out, 0xAE );
			encode_byte ( out, 0xF0 );

			return true;

		case machine_op::GS_LOAD:
		case machine_op::FS_LOAD: {

			if ( a.kind != machine_kind::REGISTER || machine_is_float_register ( a.reg ) || b.kind != machine_kind::IMMEDIATE )
				return false;

			int32_t number = x64_encode_number ( a.reg );

			encode_byte ( out, one.op == machine_op::GS_LOAD ? 0x65 : 0x64 );
			encode_byte ( out, static_cast < uint8_t > ( ( wide ? 0x48 : 0x40 ) | ( number >= 8 ? 0x04 : 0x00 ) ) );

			if ( one.size < 4 ) {

				encode_byte ( out, 0x0F );
				encode_byte ( out, one.size == 1 ? 0xB6 : 0xB7 );

			} else {

				encode_byte ( out, 0x8B );

			}

			encode_byte ( out, static_cast < uint8_t > ( ( ( number & 7 ) << 3 ) | 0x04 ) );
			encode_byte ( out, 0x25 );
			encode_value ( out, b.value, 4 );

			return true;

		}

		case machine_op::PROBE: {

			const uint8_t loop [ 18 ] = { 0x49, 0x89, 0xE3, 0x49, 0x81, 0xEB, 0x00, 0x10, 0x00, 0x00, 0x4D, 0x85, 0x1B, 0x4D, 0x39, 0xD3, 0x75, 0xF1 };

			encode_byte ( out, 0x4C );
			encode_byte ( out, 0x8D );
			encode_byte ( out, 0x94 );
			encode_byte ( out, 0x24 );
			encode_value ( out, -a.value, 4 );
			out.bytes.add ( loop, 18 );

			return true;

		}

		case machine_op::ADD_SECREL: {

			if ( a.kind != machine_kind::REGISTER || machine_is_float_register ( a.reg ) || b.symbol < 0 )
				return false;

			int32_t number = x64_encode_number ( a.reg );
			encode_fixup fixup;

			bool slot = b.kind == machine_kind::MEMORY;

			encode_byte ( out, static_cast < uint8_t > ( 0x48 | ( number < 8 ? 0x00 : slot ? 0x04 : 0x01 ) ) );
			encode_byte ( out, slot ? 0x03 : 0x81 );
			encode_byte ( out, static_cast < uint8_t > ( slot ? 0x05 | ( number & 7 ) << 3 : 0xC0 | ( number & 7 ) ) );
			fixup.offset = out.bytes.count ( );
			fixup.symbol = b.symbol;
			fixup.addend = 0;
			fixup.kind = slot ? ENCODE_THREAD_SLOT : ENCODE_SECTION_RELATIVE;
			out.fixups.push ( fixup );
			encode_value ( out, 0, 4 );

			return true;

		}

		default:

			return false;

	}

}
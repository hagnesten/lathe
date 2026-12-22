#include "code/compile/back/machine/machine.h"

code::machine_operand code::machine_register ( int32_t reg, uint8_t size ) {

	machine_operand made;

	made.kind = machine_kind::REGISTER;
	made.reg = reg;
	made.size = size;

	return made;

}

code::machine_operand code::machine_immediate ( int64_t value, uint8_t size ) {

	machine_operand made;

	made.kind = machine_kind::IMMEDIATE;
	made.value = value;
	made.size = size;

	return made;

}

code::machine_operand code::machine_memory ( int32_t base, int64_t displacement, uint8_t size ) {

	machine_operand made;

	made.kind = machine_kind::MEMORY;
	made.reg = base;
	made.value = displacement;
	made.size = size;

	return made;

}

code::machine_operand code::machine_slot_memory ( int32_t slot, int64_t displacement, uint8_t size ) {

	machine_operand made;

	made.kind = machine_kind::MEMORY;
	made.slot = slot;
	made.value = displacement;
	made.size = size;

	return made;

}

code::machine_operand code::machine_symbol_memory ( int32_t symbol, int64_t displacement, uint8_t size ) {

	machine_operand made;

	made.kind = machine_kind::MEMORY;
	made.symbol = symbol;
	made.value = displacement;
	made.size = size;

	return made;

}

bool code::machine_is_float_register ( int32_t reg ) {

	return reg >= MACHINE_XMM0 && reg <= MACHINE_XMM15;

}

bool code::machine_is_virtual ( int32_t reg ) {

	return reg >= MACHINE_FIRST_VIRTUAL;

}

int32_t code::machine_new_register ( machine_function& into, bool is_float ) {

	into.classes.push ( is_float ? 1 : 0 );
	into.hints.push ( -1 );

	return MACHINE_FIRST_VIRTUAL + into.classes.count ( ) - 1;

}

code::machine_instruction& code::machine_add ( machine_function& into, int32_t block, machine_op op, uint8_t size, const machine_operand& a, const machine_operand& b ) {

	machine_instruction& made = into.blocks [ block ].code.emplace ( );

	made.op = op;
	made.size = size;
	made.a = a;
	made.b = b;

	return made;

}

bool code::machine_fits_32 ( int64_t value ) {

	return value >= -2147483648ll && value <= 2147483647ll;

}

uint8_t code::machine_flip ( uint8_t condition ) {

	switch ( condition ) {

		case MACHINE_CC_B: return MACHINE_CC_A;
		case MACHINE_CC_A: return MACHINE_CC_B;
		case MACHINE_CC_AE: return MACHINE_CC_BE;
		case MACHINE_CC_BE: return MACHINE_CC_AE;
		case MACHINE_CC_L: return MACHINE_CC_G;
		case MACHINE_CC_G: return MACHINE_CC_L;
		case MACHINE_CC_LE: return MACHINE_CC_GE;
		case MACHINE_CC_GE: return MACHINE_CC_LE;
		default: return condition;

	}

}

uint8_t code::machine_negate ( uint8_t condition ) {

	return static_cast < uint8_t > ( condition ^ 1 );

}

const char* code::machine_op_name ( machine_op op ) {

	const char* names [ MACHINE_OP_COUNT ] = { "nop", "mov", "movzx", "movsx", "lea", "add", "sub", "and", "or", "xor", "cmp", "test", "imul", "imul3", "neg", "not", "shl", "shr", "sar", "extend_ax", "idiv", "div", "setcc", "cmov", "jcc", "jmp", "call", "ret", "push", "pop", "movss", "movsd", "movaps", "addss", "subss", "mulss", "divss", "sqrtss", "addsd", "subsd", "mulsd", "divsd", "sqrtsd", "ucomiss", "ucomisd", "cvtsi2ss", "cvtsi2sd", "cvttss2si", "cvttsd2si", "cvtss2sd", "cvtsd2ss", "xorps", "andps", "movd", "ud2", "copy", "rep_movsb", "rep_stosb", "probe", "raw", "cmpxchg", "xadd", "xchg", "pause", "mfence", "gs_load", "add_secrel", "mul_wide", "imul_wide", "bsr", "bsf", "bswap" };
	int32_t index = static_cast < int32_t > ( op );

	return index >= 0 && index < MACHINE_OP_COUNT ? names [ index ] : "?";

}
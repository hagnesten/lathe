#include "code/compile/back/machine/machine.h"

code::machine_rules code::machine_rules_of ( os::system_kind system ) {

	const int32_t xmm = MACHINE_XMM0;

	if ( system == os::system_kind::LINUX )
		return {
			{ MACHINE_RDI, MACHINE_RSI, MACHINE_RDX, MACHINE_RCX, MACHINE_R8, MACHINE_R9 }, 6, 8, false, 0, 0xFFFF0FC7u, 0x0000F028u,
			{ MACHINE_RAX, MACHINE_RCX, MACHINE_RDX, MACHINE_RSI, MACHINE_RDI, MACHINE_R8, MACHINE_R9, MACHINE_R10, MACHINE_R11, MACHINE_RBX, MACHINE_RBP, MACHINE_R12, MACHINE_R13, MACHINE_R14, MACHINE_R15 },
			{ xmm, xmm + 1, xmm + 2, xmm + 3, xmm + 4, xmm + 5, xmm + 6, xmm + 7, xmm + 8, xmm + 9, xmm + 10, xmm + 11, xmm + 12, xmm + 13, xmm + 14, xmm + 15 }
		};

	return {
		{ MACHINE_RCX, MACHINE_RDX, MACHINE_R8, MACHINE_R9 }, 4, 4, true, 32, 0x003F0F07u, 0xFFC0F0E8u,
		{ MACHINE_RAX, MACHINE_RCX, MACHINE_RDX, MACHINE_R8, MACHINE_R9, MACHINE_R10, MACHINE_R11, MACHINE_RBX, MACHINE_RSI, MACHINE_RDI, MACHINE_RBP, MACHINE_R12, MACHINE_R13, MACHINE_R14, MACHINE_R15 },
		{ xmm, xmm + 1, xmm + 2, xmm + 3, xmm + 4, xmm + 5, xmm + 6, xmm + 7, xmm + 8, xmm + 9, xmm + 10, xmm + 11, xmm + 12, xmm + 13, xmm + 14, xmm + 15 }
	};

}

int32_t code::machine_next_place ( const machine_rules& rules, machine_places& used, bool is_float ) {

	int32_t taken = rules.by_position ? used.given : is_float ? used.floats : used.integers;

	used.given++;

	if ( taken >= ( is_float ? rules.float_count : rules.integer_count ) ) {

		used.stacked++;

		return -1;

	}

	if ( is_float )
		used.floats++;
	else
		used.integers++;

	return is_float ? MACHINE_XMM0 + taken : rules.integers [ taken ];

}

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

int32_t code::machine_new_register ( machine_function& into, uint8_t kind ) {

	into.classes.push ( kind );

	return MACHINE_FIRST_VIRTUAL + into.classes.count ( ) - 1;

}

code::machine_instruction& code::machine_add ( machine_function& into, int32_t block, machine_op op, uint8_t size, const machine_operand& a, const machine_operand& b ) {

	machine_instruction& made = into.blocks [ block ].code.emplace ( );

	made.op = op;
	made.size = size;
	made.a = a;
	made.b = b;
	made.place = into.place;

	return made;

}

bool code::machine_jumps ( machine_op op ) {

	return op == machine_op::JCC || op == machine_op::JMP;

}

bool code::machine_ends ( machine_op op ) {

	return op == machine_op::JMP || op == machine_op::RET || op == machine_op::UD2;

}

void code::machine_successors ( const machine_function& from, int32_t block, stock::list < int32_t >& out ) {

	const stock::list < machine_instruction >& code = from.blocks [ block ].code;

	for ( const machine_instruction& one : code ) {

		if ( machine_jumps ( one.op ) && !out.has ( one.target ) )
			out.push ( one.target );

		if ( one.unwind >= 0 && !out.has ( one.unwind ) )
			out.push ( one.unwind );

	}

	if ( ( code.empty ( ) || !machine_ends ( code.back ( ).op ) ) && block + 1 < from.blocks.count ( ) && !out.has ( block + 1 ) )
		out.push ( block + 1 );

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

	const char* names [ MACHINE_OP_COUNT ] = { "nop", "mov", "movzx", "movsx", "lea", "add", "sub", "and", "or", "xor", "cmp", "test", "imul", "imul3", "neg", "not", "shl", "shr", "sar", "extend_ax", "idiv", "div", "setcc", "cmov", "jcc", "jmp", "call", "ret", "push", "pop", "movss", "movsd", "movaps", "addss", "subss", "mulss", "divss", "sqrtss", "addsd", "subsd", "mulsd", "divsd", "sqrtsd", "minss", "maxss", "minsd", "maxsd", "ucomiss", "ucomisd", "cvtsi2ss", "cvtsi2sd", "cvttss2si", "cvttsd2si", "cvtss2sd", "cvtsd2ss", "xorps", "andps", "movd", "ud2", "copy", "rep_movsb", "rep_stosb", "probe", "raw", "cmpxchg", "xadd", "xchg", "pause", "mfence", "gs_load", "fs_load", "add_secrel", "mul_wide", "imul_wide", "bsr", "bsf", "bswap", "movups", "lanes" };
	int32_t index = static_cast < int32_t > ( op );

	return index >= 0 && index < MACHINE_OP_COUNT ? names [ index ] : "?";

}
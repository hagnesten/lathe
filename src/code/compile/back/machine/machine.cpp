#include "code/compile/back/machine/machine.h"
#include "code/compile/back/arm64/arm_rules/arm_rules.h"
#include "code/compile/back/x64/x64_rules/x64_rules.h"

constinit const code::machine_trait code::machine_traits [ MACHINE_OP_COUNT ] = {

	{ "nop", 0 },
	{ "mov", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "movzx", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "movsx", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "lea", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "add", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "sub", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "and", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "or", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "xor", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A | MACHINE_CLEARS },
	{ "cmp", MACHINE_TAKES_A | MACHINE_TAKES_B },
	{ "test", MACHINE_TAKES_A | MACHINE_TAKES_B },
	{ "imul", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "imul3", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "neg", MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "not", MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "shl", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "shr", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "sar", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "extend_ax", MACHINE_GIVES_A },
	{ "idiv", MACHINE_TAKES_A },
	{ "div", MACHINE_TAKES_A },
	{ "setcc", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "cmov", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "jcc", MACHINE_TAKES_A },
	{ "jmp", 0 },
	{ "call", MACHINE_TAKES_A },
	{ "ret", 0 },
	{ "push", 0 },
	{ "pop", 0 },
	{ "movss", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "movsd", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "movaps", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "addss", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "subss", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "mulss", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "divss", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "sqrtss", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "addsd", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "subsd", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "mulsd", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "divsd", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "sqrtsd", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "minss", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "maxss", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "minsd", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "maxsd", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "ucomiss", MACHINE_TAKES_A | MACHINE_TAKES_B },
	{ "ucomisd", MACHINE_TAKES_A | MACHINE_TAKES_B },
	{ "cvtsi2ss", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "cvtsi2sd", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "cvttss2si", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "cvttsd2si", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "cvtss2sd", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "cvtsd2ss", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "xorps", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A | MACHINE_CLEARS },
	{ "andps", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "movd", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "ud2", 0 },
	{ "copy", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "rep_movsb", 0 },
	{ "rep_stosb", 0 },
	{ "probe", 0 },
	{ "raw", 0 },
	{ "cmpxchg", MACHINE_TAKES_A | MACHINE_TAKES_B },
	{ "xadd", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "xchg", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "pause", 0 },
	{ "mfence", 0 },
	{ "gs_load", MACHINE_GIVES_A },
	{ "fs_load", MACHINE_GIVES_A },
	{ "add_secrel", MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "mul_wide", MACHINE_TAKES_A },
	{ "imul_wide", MACHINE_TAKES_A },
	{ "bsr", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "bsf", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "bswap", MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "movups", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "lanes", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_number", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_real", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_address", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_load", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_load_signed", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_load_first", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_store", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_store_last", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_form", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_form_keep", MACHINE_TAKES_B | MACHINE_TAKES_A | MACHINE_GIVES_A },
	{ "arm_form_takes", MACHINE_TAKES_B | MACHINE_TAKES_A },
	{ "arm_atomic", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_thread", MACHINE_TAKES_B | MACHINE_GIVES_A },
	{ "arm_copy_loop", 0 },
	{ "arm_zero_loop", 0 }

};

code::machine_rules code::machine_rules_of ( os::system_kind system, os::processor_kind processor ) {

	return processor == os::processor_kind::ARM64 ? arm_rules_of ( system ) : x64_rules_of ( system );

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

	return is_float ? rules.first_float + taken : rules.integers [ taken ];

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

	int32_t index = static_cast < int32_t > ( op );

	return index >= 0 && index < MACHINE_OP_COUNT ? machine_traits [ index ].name : "?";

}
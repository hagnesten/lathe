#include "code/compile/back/arm64/arm_known/arm_known.h"

const code::arm_known_function code::arm_known_functions [ ] = {

	{ "fma", "dddd", 0x1F400000 },
	{ "fmaf", "ffff", 0x1F000000 },
	{ "floor", "dd", 0x1E654000 },
	{ "floorf", "ff", 0x1E254000 },
	{ "ceil", "dd", 0x1E64C000 },
	{ "ceilf", "ff", 0x1E24C000 },
	{ "trunc", "dd", 0x1E65C000 },
	{ "truncf", "ff", 0x1E25C000 },
	{ "round", "dd", 0x1E664000 },
	{ "roundf", "ff", 0x1E264000 },
	{ "rint", "dd", 0x1E674000 },
	{ "rintf", "ff", 0x1E274000 },
	{ "nearbyint", "dd", 0x1E67C000 },
	{ "nearbyintf", "ff", 0x1E27C000 },
	{ "fabs", "dd", 0x1E60C000 },
	{ "fabsf", "ff", 0x1E20C000 },
	{ "fmin", "ddd", 0x1E607800 },
	{ "fminf", "fff", 0x1E207800 },
	{ "fmax", "ddd", 0x1E606800 },
	{ "fmaxf", "fff", 0x1E206800 },
	{ "abs", "ii", ARM_KNOWN_NEGATES },
	{ "labs", "nn", ARM_KNOWN_NEGATES },
	{ "llabs", "ll", ARM_KNOWN_NEGATES },
	{ nullptr, nullptr, 0 }

};

code::ir_type code::arm_known_type ( const select_state& s, char letter ) {

	switch ( letter ) {

		case 'd': return ir_type::F64;
		case 'f': return ir_type::F32;
		case 'l': return ir_type::I64;
		case 'n': return s.module->system == os::system_kind::LINUX ? ir_type::I64 : ir_type::I32;
		default: return ir_type::I32;

	}

}

const code::arm_known_function* code::arm_known_find ( const select_state& s, const ir_instruction& one ) {

	if ( !s.module->optimize || !s.module->hosted || ( one.flags & ( IR_DIRECT | IR_PLACED | IR_WIDE ) ) != IR_DIRECT )
		return nullptr;

	const ir_symbol& named = s.module->symbols [ static_cast < int32_t > ( one.number ) ];

	if ( named.defined || named.name.size ( ) > 10 )
		return nullptr;

	for ( const arm_known_function* known = arm_known_functions; known->name; known++ ) {

		if ( named.name != known->name )
			continue;

		bool fits = one.type == arm_known_type ( s, known->types [ 0 ] ) && stock::length ( known->types ) == one.count + 1;

		for ( int32_t i = 0; fits && i < one.count; i++ )
			fits = s.from->values [ s.from->operands [ one.first + i ] ].type == arm_known_type ( s, known->types [ i + 1 ] );

		return fits ? known : nullptr;

	}

	return nullptr;

}

bool code::arm_known_call ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];
	const arm_known_function* known = arm_known_find ( s, one );

	if ( !known )
		return false;

	int32_t given [ 3 ] = { -1, -1, -1 };
	int32_t made = select_vreg ( s, value );

	for ( int32_t i = 0; i < one.count; i++ )
		given [ i ] = arm_select_register ( s, s.from->operands [ one.first + i ] );

	if ( known->word == ARM_KNOWN_NEGATES ) {

		uint8_t width = select_size ( one.type );

		arm_select_form ( s, arm_select_wide ( ARM_SUBS_NUMBER, width ), ARM_SELECT_ZERO, given [ 0 ] );
		arm_select_form ( s, arm_select_wide ( ARM_KNOWN_NEGATES, width ) | static_cast < uint32_t > ( ARM_CC_GE ) << 12, made, given [ 0 ], given [ 0 ] );

		return true;

	}

	arm_select_form ( s, known->word, made, given [ 0 ], given [ 1 ], given [ 2 ] );

	return true;

}
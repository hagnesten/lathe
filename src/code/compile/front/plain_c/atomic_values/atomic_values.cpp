#include "code/compile/front/plain_c/atomic_values/atomic_values.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/atomics/atomics.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

bool code::atomic_values_are ( const translation& t, int32_t type ) {

	return ( types_qualifiers ( t.types, type ) & TYPES_ATOMIC ) != 0;

}

code::ir_type code::atomic_values_width ( translation& t, int32_t type, int32_t place ) {

	int64_t size = scopes_size ( t, type );

	switch ( size ) {

		case 1: return ir_type::I8;
		case 2: return ir_type::I16;
		case 4: return ir_type::I32;
		case 8: return ir_type::I64;

	}

	stock::writer message;

	message.add ( "an _Atomic value has 1, 2, 4 or 8 bytes, not " ).number ( size );
	read_problem ( t, place, message );

	return ir_type::NONE;

}

int32_t code::atomic_values_bits ( translation& t, ir_type width, const operand& value ) {

	int32_t held = convert_materialize ( t, value );

	return types_is_floating ( t.types, value.type ) ? lower_add ( t, ir_op::BITS, width, held ) : held;

}

code::operand code::atomic_values_assign ( translation& t, const operand& target, const operand& given, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, target.type );
	ir_type width = atomic_values_width ( t, plain, place );
	bool whole = types_is_record ( t.types, plain ) && convert_same_unqualified ( t, given.type, plain );
	operand converted = whole ? given : convert_to ( t, given, plain, place, false );

	if ( width == ir_type::NONE || expressions_is_bad ( converted ) )
		return expressions_bad ( );

	int32_t bits = whole ? lower_load ( t, width, convert_address ( t, given ).value ) : atomic_values_bits ( t, width, converted );

	lower_add ( t, ir_op::ATOMIC_SWAP, width, target.value, bits );

	return converted;

}

code::operand code::atomic_values_change ( translation& t, uint32_t mark, const operand& target, const operand& given, bool before, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, target.type );
	ir_type width = atomic_values_width ( t, plain, place );
	operand right = convert_value ( t, given );
	operand held;

	if ( types_is_record ( t.types, plain ) ) {

		read_problem ( t, place, "an _Atomic struct or complex value changes only by an assignment" );

		return expressions_bad ( );

	}

	held.kind = operand_kind::VALUE;
	held.type = plain;

	if ( width == ir_type::NONE || expressions_is_bad ( right ) )
		return expressions_bad ( );

	if ( !lower_live ( t ) )
		return held;

	int32_t first = expressions_atomic_load ( t, width, target.value );
	int32_t start = lower_here ( t );
	int32_t again = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_jump ( t, again );
	lower_enter ( t, again );

	int32_t old = lower_phi ( t, width );

	held.value = types_is_floating ( t.types, plain ) ? lower_add ( t, ir_op::BITS, lower_type ( t, plain ), old ) : old;

	operand changed = expressions_arithmetic ( t, mark, held, right, place );
	operand made = convert_to ( t, changed, plain, place, true );

	if ( expressions_is_bad ( made ) )
		return made;

	made.value = convert_materialize ( t, made );
	made.kind = operand_kind::VALUE;

	int32_t bits = atomic_values_bits ( t, width, made );
	int32_t seen = lower_add ( t, ir_op::ATOMIC_CAS, width, target.value, old, bits );
	int32_t back = lower_here ( t );

	lower_phi_add ( t, old, start, first );
	lower_phi_add ( t, old, back, seen );
	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, seen, old ), done, again );
	lower_enter ( t, done );

	return before ? held : made;

}
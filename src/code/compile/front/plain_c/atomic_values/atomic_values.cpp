#include "code/compile/front/plain_c/atomic_values/atomic_values.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/atomic_objects/atomic_objects.h"
#include "code/compile/front/expressions/atomics/atomics.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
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

bool code::atomic_values_outside ( translation& t, int32_t type ) {

	return scopes_size ( t, type ) > 8;

}

code::operand code::atomic_values_place ( translation& t, int32_t type, int32_t address ) {

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_pointer ( t.types, type );
	made.value = address;

	return made;

}

code::operand code::atomic_values_called ( translation& t, const char* name, int32_t type, const int32_t* addresses, int32_t count, int32_t place ) {

	const supplied_function* called = supplied_named ( names_intern ( t.names, name ) );
	operand order = convert_constant ( types_builtin ( type_kind::INT ), SUPPLIED_STRICT_ORDER );
	stock::list < operand > given;

	for ( int32_t i = 0; i < count; i++ )
		given.push ( atomic_values_place ( t, type, addresses [ i ] ) );

	given.push ( order );

	if ( called->op == ir_op::ATOMIC_CAS )
		given.push ( order );

	return atomic_objects_library ( t, *called, scopes_size ( t, type ), given, place );

}

int32_t code::atomic_values_read ( translation& t, int32_t type, int32_t address, int32_t place ) {

	int32_t pair [ 2 ] = { address, lower_slot ( t, scopes_size ( t, type ), scopes_align ( t, type ) ) };

	atomic_values_called ( t, "__atomic_load", type, pair, 2, place );

	return pair [ 1 ];

}

code::operand code::atomic_values_change_outside ( translation& t, uint32_t mark, const operand& target, const operand& right, bool before, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, target.type );
	ir_type width = lower_type ( t, plain );
	int32_t aimed [ 3 ] = { target.value, atomic_values_read ( t, plain, target.value, place ), lower_slot ( t, scopes_size ( t, plain ), scopes_align ( t, plain ) ) };
	int32_t again = lower_block ( t );
	int32_t done = lower_block ( t );
	operand held;

	lower_jump ( t, again );
	lower_enter ( t, again );
	held.kind = operand_kind::VALUE;
	held.type = plain;
	held.value = lower_load ( t, width, aimed [ 1 ] );

	operand made = convert_to ( t, expressions_arithmetic ( t, mark, held, right, place ), plain, place, true );

	if ( expressions_is_bad ( made ) )
		return made;

	made.value = convert_materialize ( t, made );
	made.kind = operand_kind::VALUE;
	lower_store ( t, aimed [ 2 ], made.value );

	operand same = atomic_values_called ( t, "__atomic_compare_exchange", plain, aimed, 3, place );

	int32_t truth = -1;
	int32_t known = -1;

	convert_condition ( t, same, place, truth, known );
	lower_branch ( t, truth, done, again );
	lower_enter ( t, done );

	return before ? held : made;

}

code::operand code::atomic_values_assign ( translation& t, const operand& target, const operand& given, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, target.type );
	bool outside = atomic_values_outside ( t, plain );
	ir_type width = outside ? lower_type ( t, plain ) : atomic_values_width ( t, plain, place );
	bool whole = types_is_record ( t.types, plain ) && convert_same_unqualified ( t, given.type, plain );
	operand converted = whole ? given : convert_to ( t, given, plain, place, false );

	if ( ( width == ir_type::NONE && !outside ) || expressions_is_bad ( converted ) )
		return expressions_bad ( );

	if ( outside && lower_live ( t ) ) {

		int32_t pair [ 2 ] = { target.value, whole ? convert_address ( t, given ).value : lower_slot ( t, scopes_size ( t, plain ), scopes_align ( t, plain ) ) };

		if ( !whole )
			lower_store ( t, pair [ 1 ], convert_materialize ( t, converted ) );

		atomic_values_called ( t, "__atomic_store", plain, pair, 2, place );

		return converted;

	}

	int32_t bits = whole ? lower_load ( t, width, convert_address ( t, given ).value ) : atomic_values_bits ( t, width, converted );

	lower_add ( t, ir_op::ATOMIC_SWAP, width, target.value, bits );

	return converted;

}

code::operand code::atomic_values_change ( translation& t, uint32_t mark, const operand& target, const operand& given, bool before, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, target.type );
	bool outside = atomic_values_outside ( t, plain );
	ir_type width = outside ? lower_type ( t, plain ) : atomic_values_width ( t, plain, place );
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

	if ( outside )
		return atomic_values_change_outside ( t, mark, target, right, before, place );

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
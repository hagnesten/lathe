#include "code/compile/front/expressions/atomics/atomics.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/plain_c/atomic_values/atomic_values.h"
#include "code/compile/front/reader/reader.h"

int32_t code::expressions_atomic_load ( translation& t, ir_type width, int32_t address ) {

	int32_t made = lower_load ( t, width, address );

	lower_volatile ( t, made );
	lower_ordered ( t, made );

	return made;

}

int32_t code::expressions_atomic_changed ( translation& t, ir_op op, ir_type width, int32_t before, int32_t given ) {

	if ( op != ir_op::NOT )
		return lower_add ( t, op, width, before, given );

	return lower_add ( t, ir_op::NOT, width, lower_add ( t, ir_op::AND, width, before, given ) );

}

int32_t code::expressions_atomic_change ( translation& t, ir_op op, ir_type width, int32_t address, int32_t given ) {

	if ( op == ir_op::ADD )
		return lower_add ( t, ir_op::ATOMIC_ADD, width, address, given );

	if ( op == ir_op::SUB )
		return lower_add ( t, ir_op::ATOMIC_ADD, width, address, lower_add ( t, ir_op::NEG, width, given ) );

	if ( !lower_live ( t ) )
		return -1;

	int32_t first = expressions_atomic_load ( t, width, address );
	int32_t start = lower_here ( t );
	int32_t again = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_jump ( t, again );
	lower_enter ( t, again );

	int32_t before = lower_phi ( t, width );
	int32_t seen = lower_add ( t, ir_op::ATOMIC_CAS, width, address, before, expressions_atomic_changed ( t, op, width, before, given ) );

	lower_phi_add ( t, before, start, first );
	lower_phi_add ( t, before, again, seen );
	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, seen, before ), done, again );
	lower_enter ( t, done );

	return seen;

}

int32_t code::expressions_atomic_compare ( translation& t, ir_type width, int32_t address, int32_t expected, int32_t wanted ) {

	int32_t before = lower_load ( t, width, expected );
	int32_t seen = lower_add ( t, ir_op::ATOMIC_CAS, width, address, before, wanted );
	int32_t same = lower_add ( t, ir_op::EQ, ir_type::B, seen, before );
	int32_t failed = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_branch ( t, same, done, failed );
	lower_enter ( t, failed );
	lower_store ( t, expected, seen );
	lower_jump ( t, done );
	lower_enter ( t, done );

	return same;

}

bool code::expressions_atomic_order ( translation& t, bool& strict ) {

	operand order;

	if ( !read_expect ( t, "," ) )
		return false;

	order = convert_value ( t, expressions_assignment ( t ) );
	strict = order.kind != operand_kind::CONSTANT || order.number == SUPPLIED_STRICT_ORDER;

	return !expressions_is_bad ( order );

}

code::operand code::expressions_atomic ( translation& t, const supplied_function& called, int32_t place ) {

	operand target = convert_value ( t, expressions_assignment ( t ) );

	if ( expressions_is_bad ( target ) )
		return target;

	int32_t type = types_is_pointer ( t.types, target.type ) ? types_unqualified ( t.types, types_at ( t.types, target.type ).base ) : 0;
	bool changes = called.kind == supplied_kind::ATOMIC_BEFORE || called.kind == supplied_kind::ATOMIC_AFTER;
	bool fits = changes ? types_is_integer ( t.types, type ) || types_is_pointer ( t.types, type ) : types_is_scalar ( t.types, type );

	if ( !fits ) {

		stock::writer message;

		message.add ( called.name ).add ( changes ? " needs a pointer to an integer or to a pointer" : " needs a pointer to a number, an enum or a pointer" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	bool floating = types_is_floating ( t.types, type );
	ir_type width = floating ? atomic_values_width ( t, type, place ) : lower_type ( t, type );
	int32_t address = convert_materialize ( t, target );
	int32_t given = -1;
	bool strict = called.kind != supplied_kind::ATOMIC_RELEASE;
	operand expected;
	operand made;

	made.kind = operand_kind::VALUE;
	made.type = type;

	if ( called.kind == supplied_kind::ATOMIC_COMPARE ) {

		if ( !read_expect ( t, "," ) )
			return expressions_bad ( );

		expected = convert_to ( t, expressions_assignment ( t ), types_pointer ( t.types, type ), place, false );

		if ( expressions_is_bad ( expected ) )
			return expected;

	}

	if ( called.kind == supplied_kind::ATOMIC_RELEASE ) {

		given = lower_constant ( t, width, 0 );

	} else if ( called.kind != supplied_kind::ATOMIC_LOAD ) {

		if ( !read_expect ( t, "," ) )
			return expressions_bad ( );

		operand value = convert_to ( t, expressions_assignment ( t ), changes && types_is_pointer ( t.types, type ) ? types_builtin ( type_kind::LLONG ) : type, place, false );

		if ( expressions_is_bad ( value ) )
			return value;

		given = atomic_values_bits ( t, width, value );

	}

	int32_t orders = called.kind == supplied_kind::ATOMIC_COMPARE ? ( called.shape [ 0 ] == 0 ? 3 : 2 ) : called.shape [ 0 ] == 0 ? 1 : 0;

	for ( int32_t i = 0; i < orders; i++ )
		if ( !expressions_atomic_order ( t, strict ) )
			return expressions_bad ( );

	switch ( called.kind ) {

		case supplied_kind::ATOMIC_LOAD:

			made.value = expressions_atomic_load ( t, width, address );

			if ( floating )
				made.value = lower_add ( t, ir_op::BITS, lower_type ( t, type ), made.value );

			return made;

		case supplied_kind::ATOMIC_STORE:
		case supplied_kind::ATOMIC_RELEASE:

			if ( strict )
				lower_add ( t, ir_op::ATOMIC_SWAP, width, address, given );
			else
				lower_store_ordered ( t, address, given );

			made.kind = operand_kind::NONE;
			made.type = types_builtin ( type_kind::VOID );

			return made;

		case supplied_kind::ATOMIC_SWAP:

			made.value = lower_add ( t, ir_op::ATOMIC_SWAP, width, address, given );

			if ( floating )
				made.value = lower_add ( t, ir_op::BITS, lower_type ( t, type ), made.value );

			return made;

		case supplied_kind::ATOMIC_COMPARE:

			made.type = types_builtin ( type_kind::BOOL );
			made.condition = true;
			made.value = expressions_atomic_compare ( t, width, address, convert_materialize ( t, expected ), given );

			return made;

		default:

			made.value = expressions_atomic_change ( t, called.op, width, address, given );

			if ( called.kind == supplied_kind::ATOMIC_AFTER )
				made.value = expressions_atomic_changed ( t, called.op, width, made.value, given );

			return made;

	}

}
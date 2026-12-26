#include "code/compile/front/expressions/reals/reals.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/types/types.h"

code::operand code::reals ( translation& t, const supplied_function& called, int32_t place ) {

	if ( called.kind == supplied_kind::REAL_CLASS )
		return reals_class ( t, place );

	if ( called.kind == supplied_kind::REAL_SIZE ) {

		operand sized = convert_to ( t, expressions_assignment ( t ), types_builtin ( supplied_letter ( called.shape [ 0 ] ) ), place, false );

		if ( expressions_is_bad ( sized ) )
			return sized;

		sized.value = reals_size ( t, lower_type ( t, sized.type ), convert_materialize ( t, sized ) );
		sized.kind = operand_kind::VALUE;

		return sized;

	}

	int32_t values [ 2 ] = { -1, -1 };
	bool orders = called.kind == supplied_kind::REAL_ORDER;
	int32_t type = reals_given ( t, orders ? 2 : 1, place, values );

	if ( type == 0 )
		return expressions_bad ( );

	ir_type width = lower_type ( t, type );
	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_builtin ( type_kind::INT );

	if ( orders )
		made.value = lower_add ( t, ir_op::EXTEND_U, ir_type::I32, reals_order ( t, called.op, values [ 0 ], values [ 1 ] ) );
	else
		made.value = reals_test ( t, called.kind, width, values [ 0 ] );

	return made;

}

int32_t code::reals_given ( translation& t, int32_t count, int32_t place, int32_t ( & values ) [ 2 ] ) {

	operand given [ 2 ];
	int32_t type = types_builtin ( type_kind::FLOAT );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( i > 0 && !read_expect ( t, "," ) )
			return 0;

		given [ i ] = convert_value ( t, expressions_assignment ( t ) );

		if ( expressions_is_bad ( given [ i ] ) )
			return 0;

		int32_t plain = types_unqualified ( t.types, given [ i ].type );

		if ( !types_is_arithmetic ( t.types, plain ) ) {

			read_problem ( t, place, "this built-in function needs a number" );

			return 0;

		}

		if ( types_kind ( t.types, plain ) == type_kind::LDOUBLE || types_kind ( t.types, plain ) == type_kind::FLOAT128 || !types_is_floating ( t.types, plain ) || types_kind ( t.types, type ) == type_kind::FLOAT )
			type = types_is_floating ( t.types, plain ) ? plain : types_kind ( t.types, type ) == type_kind::FLOAT ? types_builtin ( type_kind::DOUBLE ) : type;

	}

	for ( int32_t i = 0; i < count; i++ )
		values [ i ] = convert_materialize ( t, convert_arithmetic ( t, given [ i ], type ) );

	return type;

}

int32_t code::reals_constant ( translation& t, ir_type width, double value ) {

	if ( ir_is_long_real ( width ) )
		return lower_real ( t, width, value );

	return convert_materialize ( t, convert_real ( types_builtin ( width == ir_type::F32 ? type_kind::FLOAT : type_kind::DOUBLE ), value ) );

}

int32_t code::reals_least ( translation& t, ir_type width ) {

	return ir_is_long_real ( width ) ? longs_least ( t, width ) : reals_constant ( t, width, width == ir_type::F32 ? 0x1p-126 : 0x1p-1022 );

}

int32_t code::reals_size ( translation& t, ir_type width, int32_t value ) {

	if ( ir_is_long_real ( width ) )
		return longs_size ( t, width, value );

	bool single = width == ir_type::F32;
	ir_type whole = single ? ir_type::I32 : ir_type::I64;
	int32_t bits = lower_add ( t, ir_op::BITS, whole, value );
	int32_t mask = lower_constant ( t, whole, single ? 0x7FFFFFFF : 0x7FFFFFFFFFFFFFFF );

	return lower_add ( t, ir_op::BITS, width, lower_add ( t, ir_op::AND, whole, bits, mask ) );

}

int32_t code::reals_sign ( translation& t, ir_type width, int32_t value ) {

	if ( ir_is_long_real ( width ) )
		return longs_sign ( t, width, value );

	bool single = width == ir_type::F32;
	ir_type whole = single ? ir_type::I32 : ir_type::I64;
	int32_t bits = lower_add ( t, ir_op::BITS, whole, value );
	int32_t top = lower_add ( t, ir_op::SHR_U, whole, bits, lower_constant ( t, whole, single ? 31 : 63 ) );

	return single ? top : lower_add ( t, ir_op::TRUNCATE, ir_type::I32, top );

}

int32_t code::reals_test ( translation& t, supplied_kind kind, ir_type width, int32_t value ) {

	if ( kind == supplied_kind::REAL_NEGATIVE )
		return reals_sign ( t, width, value );

	if ( kind == supplied_kind::REAL_NOT_A_NUMBER )
		return lower_add ( t, ir_op::EXTEND_U, ir_type::I32, lower_add ( t, ir_op::FNE, ir_type::B, value, value ) );

	int32_t size = reals_size ( t, width, value );
	int32_t infinite = reals_constant ( t, width, __builtin_inf ( ) );

	if ( kind == supplied_kind::REAL_FINITE )
		return lower_add ( t, ir_op::EXTEND_U, ir_type::I32, lower_add ( t, ir_op::FLT, ir_type::B, size, infinite ) );

	int32_t endless = lower_add ( t, ir_op::EXTEND_U, ir_type::I32, lower_add ( t, ir_op::FEQ, ir_type::B, size, infinite ) );

	if ( kind == supplied_kind::REAL_INFINITE )
		return endless;

	if ( kind == supplied_kind::REAL_INFINITE_SIGN ) {

		int32_t minus = lower_add ( t, ir_op::NEG, ir_type::I32, reals_sign ( t, width, value ) );
		int32_t signed_one = lower_add ( t, ir_op::OR, ir_type::I32, minus, lower_constant ( t, ir_type::I32, 1 ) );

		return lower_add ( t, ir_op::MUL, ir_type::I32, signed_one, endless );

	}

	int32_t least = reals_least ( t, width );
	int32_t large = lower_add ( t, ir_op::EXTEND_U, ir_type::I32, lower_add ( t, ir_op::FGE, ir_type::B, size, least ) );
	int32_t ends = lower_add ( t, ir_op::EXTEND_U, ir_type::I32, lower_add ( t, ir_op::FLT, ir_type::B, size, infinite ) );

	return lower_add ( t, ir_op::AND, ir_type::I32, large, ends );

}

int32_t code::reals_order ( translation& t, ir_op op, int32_t left, int32_t right ) {

	if ( op != ir_op::FNE && op != ir_op::NOP )
		return lower_add ( t, op, ir_type::B, left, right );

	ir_op first = op == ir_op::FNE ? ir_op::FLT : ir_op::FNE;
	int32_t one = lower_add ( t, first, ir_type::B, left, op == ir_op::FNE ? right : left );
	int32_t other = lower_add ( t, first, ir_type::B, right, op == ir_op::FNE ? left : right );

	return lower_add ( t, ir_op::OR, ir_type::B, one, other );

}

code::operand code::reals_class ( translation& t, int32_t place ) {

	int32_t number = types_builtin ( type_kind::INT );
	int32_t answers [ 5 ];
	int32_t values [ 2 ] = { -1, -1 };

	for ( int32_t& answer : answers ) {

		operand given = convert_to ( t, expressions_assignment ( t ), number, place, false );

		if ( expressions_is_bad ( given ) || !read_expect ( t, "," ) )
			return expressions_bad ( );

		answer = convert_materialize ( t, given );

	}

	int32_t type = reals_given ( t, 1, place, values );

	if ( type == 0 )
		return expressions_bad ( );

	ir_type width = lower_type ( t, type );
	int32_t size = reals_size ( t, width, values [ 0 ] );
	int32_t none = lower_add ( t, ir_op::FEQ, ir_type::B, size, reals_constant ( t, width, 0.0 ) );
	int32_t chosen = lower_add ( t, ir_op::SELECT, ir_type::I32, none, answers [ 4 ], answers [ 3 ] );
	int32_t large = lower_add ( t, ir_op::FGE, ir_type::B, size, reals_least ( t, width ) );
	chosen = lower_add ( t, ir_op::SELECT, ir_type::I32, large, answers [ 2 ], chosen );
	int32_t endless = lower_add ( t, ir_op::FEQ, ir_type::B, size, reals_constant ( t, width, __builtin_inf ( ) ) );
	chosen = lower_add ( t, ir_op::SELECT, ir_type::I32, endless, answers [ 1 ], chosen );
	int32_t missing = lower_add ( t, ir_op::FNE, ir_type::B, values [ 0 ], values [ 0 ] );
	operand made;

	made.kind = operand_kind::VALUE;
	made.type = number;
	made.value = lower_add ( t, ir_op::SELECT, ir_type::I32, missing, answers [ 0 ], chosen );

	return made;

}
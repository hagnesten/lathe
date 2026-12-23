#include "code/compile/front/expressions/checked/checked.h"
#include "code/compile/front/sized_integers/sized_integers.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"

int32_t code::expressions_checked_high ( translation& t, ir_op op, const int32_t* values, const bool* is_signed, int32_t low ) {

	int32_t highs [ 2 ];

	for ( int32_t i = 0; i < 2; i++ )
		highs [ i ] = is_signed [ i ] ? lower_add ( t, ir_op::SHR_S, ir_type::I64, values [ i ], lower_constant ( t, ir_type::I64, 63 ) ) : lower_constant ( t, ir_type::I64, 0 );

	if ( op == ir_op::MUL ) {

		if ( is_signed [ 0 ] == is_signed [ 1 ] )
			return lower_add ( t, is_signed [ 0 ] ? ir_op::MUL_HIGH_S : ir_op::MUL_HIGH_U, ir_type::I64, values [ 0 ], values [ 1 ] );

		int32_t negative = is_signed [ 0 ] ? 0 : 1;
		int32_t high = lower_add ( t, ir_op::MUL_HIGH_U, ir_type::I64, values [ 0 ], values [ 1 ] );

		return lower_add ( t, ir_op::SUB, ir_type::I64, high, lower_add ( t, ir_op::AND, ir_type::I64, highs [ negative ], values [ 1 - negative ] ) );

	}

	int32_t carried = op == ir_op::ADD ? lower_add ( t, ir_op::LT_U, ir_type::B, low, values [ 0 ] ) : lower_add ( t, ir_op::LT_U, ir_type::B, values [ 0 ], values [ 1 ] );
	int32_t high = lower_add ( t, op, ir_type::I64, highs [ 0 ], highs [ 1 ] );

	return lower_add ( t, op, ir_type::I64, high, lower_add ( t, ir_op::EXTEND_U, ir_type::I64, carried ) );

}

code::operand code::expressions_checked ( translation& t, const supplied_function& called, int32_t place ) {

	operand given [ 3 ];

	for ( int32_t i = 0; i < 3; i++ ) {

		given [ i ] = convert_value ( t, expressions_assignment ( t ) );

		if ( expressions_is_bad ( given [ i ] ) || ( i < 2 && !read_expect ( t, "," ) ) )
			return expressions_bad ( );

	}

	int32_t result = types_is_pointer ( t.types, given [ 2 ].type ) ? types_at ( t.types, given [ 2 ].type ).base : 0;

	bool whole = types_is_integer ( t.types, given [ 0 ].type ) && types_is_integer ( t.types, given [ 1 ].type ) && types_is_integer ( t.types, result ) && !types_is_const ( t.types, result );

	bool sized = sized_is ( t, given [ 0 ].type ) || sized_is ( t, given [ 1 ].type ) || sized_is ( t, result );

	if ( !whole || sized || lower_type ( t, convert_common ( t, convert_common ( t, given [ 0 ].type, given [ 1 ].type ), result ) ) == ir_type::I128 ) {

		stock::writer message;

		message.add ( called.name ).add ( " needs two integers and a pointer to an integer, of 64 bits at most" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	int32_t values [ 2 ];
	bool is_signed [ 2 ];
	bool narrow = true;

	for ( int32_t i = 0; i < 2; i++ ) {

		is_signed [ i ] = types_is_signed ( t.types, given [ i ].type );
		narrow = narrow && types_builtin_size ( t.types, given [ i ].type ) <= 4;
		values [ i ] = convert_materialize ( t, convert_arithmetic ( t, given [ i ], types_builtin ( is_signed [ i ] ? type_kind::LLONG : type_kind::ULLONG ) ) );

	}

	bool exact = narrow && !( called.op == ir_op::MUL && !is_signed [ 0 ] && !is_signed [ 1 ] );
	bool result_signed = types_is_signed ( t.types, result );
	ir_type stored = lower_type ( t, result );
	int32_t low = lower_add ( t, called.op, ir_type::I64, values [ 0 ], values [ 1 ] );
	int32_t sign = lower_add ( t, ir_op::SHR_S, ir_type::I64, low, lower_constant ( t, ir_type::I64, 63 ) );
	int32_t high = exact ? sign : expressions_checked_high ( t, called.op, values, is_signed, low );
	int32_t kept = stored == ir_type::I64 ? low : lower_add ( t, ir_op::TRUNCATE, stored, low );
	int32_t lost = lower_add ( t, ir_op::XOR, ir_type::I64, high, result_signed ? sign : lower_constant ( t, ir_type::I64, 0 ) );

	if ( stored != ir_type::I64 )
		lost = lower_add ( t, ir_op::OR, ir_type::I64, lost, lower_add ( t, ir_op::XOR, ir_type::I64, low, lower_add ( t, result_signed ? ir_op::EXTEND_S : ir_op::EXTEND_U, ir_type::I64, kept ) ) );

	lower_store ( t, convert_materialize ( t, given [ 2 ] ), kept );

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_builtin ( type_kind::BOOL );
	made.condition = true;
	made.value = lower_add ( t, ir_op::NE, ir_type::B, lost, lower_constant ( t, ir_type::I64, 0 ) );

	return made;

}
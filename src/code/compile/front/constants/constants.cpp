#include "code/compile/front/constants/constants.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/middle/optimize/optimize.h"

bool code::constants_prepare ( void* context, int32_t symbol ) {

	translation& t = *static_cast < translation* > ( context );

	if ( symbol < 0 || symbol >= t.symbol_functions.count ( ) || t.symbol_functions [ symbol ] < 0 )
		return false;

	int32_t function_index = t.symbol_functions [ symbol ];

	if ( ( t.functions [ function_index ].flags & FUNCTION_CONSTEXPR ) == 0 )
		return false;

	if ( !t.functions [ function_index ].emitted ) {

		if ( t.functions [ function_index ].body_first < 0 || t.functions [ function_index ].made != function_made::WRITTEN )
			return false;

		statements_function ( t, function_index );

	}

	return t.functions [ function_index ].finished;

}

bool code::constants_scalar ( translation& t, int32_t type ) {

	int32_t plain = types_unqualified ( t.types, type );

	return types_is_arithmetic ( t.types, plain ) || types_kind ( t.types, plain ) == type_kind::ENUM;

}

bool code::constants_call ( translation& t, int32_t function_index, const stock::list < operand >& arguments, int32_t place, operand& out ) {

	const function one = t.functions [ function_index ];
	const type_entry type = types_at ( t.types, one.type );
	int32_t result = types_unqualified ( t.types, type.base );

	if ( ( one.flags & FUNCTION_CONSTEXPR ) == 0 || calls_is_member ( t, function_index ) || arguments.count ( ) != type.count || type.variadic || !constants_scalar ( t, result ) || t.stopped )
		return false;

	if ( one.emitted && !one.finished )
		return false;

	stock::list < evaluate_value > values;

	for ( int32_t i = 0; i < arguments.count ( ); i++ ) {

		int32_t parameter = t.types.lists [ type.first + i ];

		if ( arguments [ i ].kind != operand_kind::CONSTANT || arguments [ i ].global >= 0 || !constants_scalar ( t, parameter ) || !constants_scalar ( t, arguments [ i ].type ) )
			return false;

		int32_t failures = t.quiet_failures;

		t.quiet++;

		operand converted = convert_to ( t, arguments [ i ], parameter, place, false );

		t.quiet--;

		bool fine = t.quiet_failures == failures && converted.kind == operand_kind::CONSTANT;

		t.quiet_failures = failures;

		if ( !fine )
			return false;

		evaluate_value made;
		ir_type lowered = lower_type ( t, types_unqualified ( t.types, parameter ) );

		made.bits = ir_is_float ( lowered ) ? optimize_bits ( lowered, converted.real ) : optimize_wrap ( lowered, converted.number );
		values.push ( made );

	}

	if ( !one.emitted ) {

		if ( one.body_first < 0 || one.made != function_made::WRITTEN )
			return false;

		statements_function ( t, function_index );

	}

	if ( !t.functions [ function_index ].finished )
		return false;

	evaluate_state state;
	evaluate_value made;

	state.module = &t.module;
	state.prepare = constants_prepare;
	state.context = &t;

	if ( !evaluate_call ( state, calls_symbol ( t, function_index ), values.data ( ), values.count ( ), made ) ) {

		t.evaluated_why = stock::text ( state.why.get ( ), state.why.size ( ) );

		return false;

	}

	if ( made.region >= 0 || made.function >= 0 )
		return false;

	ir_type lowered = lower_type ( t, result );

	if ( ir_is_float ( lowered ) )
		out = convert_real ( result, optimize_real ( lowered, made.bits ) );
	else if ( types_kind ( t.types, result ) == type_kind::BOOL )
		out = convert_bool ( made.bits != 0 );
	else
		out = convert_constant ( result, convert_wrap ( t, made.bits, result ) );

	out.place = place;

	return true;

}
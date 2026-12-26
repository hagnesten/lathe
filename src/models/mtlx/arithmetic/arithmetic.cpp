#include "models/mtlx/arithmetic/arithmetic.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

models::mtlx_value models::mtlx_twos ( const mtlx_call& at ) {

	const char* names [ ] = { "add", "subtract", "multiply", "divide", "power", "min", "max" };
	const mtlx_math maths [ ] = { mtlx_math::ADD, mtlx_math::TAKE, mtlx_math::TIMES, mtlx_math::OVER, mtlx_math::POWER, mtlx_math::LEAST, mtlx_math::MOST };
	mtlx_math what = mtlx_math::POWER;

	for ( int32_t i = 0; i < 7; i++ )
		if ( mtlx_kind_is ( at, names [ i ] ) )
			what = maths [ i ];

	mtlx_value a = mtlx_in ( at, "in1" );
	mtlx_value b = mtlx_in ( at, "in2", what == mtlx_math::TIMES || what == mtlx_math::OVER || what == mtlx_math::POWER ? 1.0f : 0.0f );

	return mtlx_kind_is ( at, "safepower" ) ? mtlx_signed_power ( at.weave, a, b ) : mtlx_do ( at.weave, what, a, b );

}

models::mtlx_value models::mtlx_signed_power ( mtlx_weave& weave, const mtlx_value& of, const mtlx_value& by ) {

	mtlx_value size = mtlx_do ( weave, mtlx_math::POWER, mtlx_do ( weave, mtlx_math::SIZE, of ), by );

	return mtlx_do ( weave, mtlx_math::TIMES, size, mtlx_sign ( weave, of ) );

}

models::mtlx_value models::mtlx_sign ( mtlx_weave& weave, const mtlx_value& of ) {

	mtlx_value back = mtlx_do ( weave, mtlx_math::TIMES, of, mtlx_number ( -1.0f ) );

	return mtlx_do ( weave, mtlx_math::TAKE, mtlx_do ( weave, mtlx_math::ABOVE, of, mtlx_number ( 0.0f ) ), mtlx_do ( weave, mtlx_math::ABOVE, back, mtlx_number ( 0.0f ) ) );

}

models::mtlx_value models::mtlx_ones ( const mtlx_call& at ) {

	mtlx_math what = mtlx_kind_is ( at, "floor" ) ? mtlx_math::WHOLE : mtlx_kind_is ( at, "fract" ) ? mtlx_math::LEFT : mtlx_kind_is ( at, "absval" ) ? mtlx_math::SIZE : mtlx_math::ROOT;

	return mtlx_do ( at.weave, what, mtlx_in ( at, "in" ) );

}

models::mtlx_value models::mtlx_waves ( const mtlx_call& at ) {

	mtlx_value turns = mtlx_do ( at.weave, mtlx_math::TIMES, mtlx_in ( at, "in" ), mtlx_number ( 0.15915494f ) );

	if ( mtlx_kind_is ( at, "sin" ) )
		return mtlx_do ( at.weave, mtlx_math::SINE, turns );

	mtlx_value across = mtlx_do ( at.weave, mtlx_math::COSINE, turns );

	return mtlx_kind_is ( at, "cos" ) ? across : mtlx_do ( at.weave, mtlx_math::OVER, mtlx_do ( at.weave, mtlx_math::SINE, turns ), across );

}

models::mtlx_value models::mtlx_rounding ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;

	if ( mtlx_kind_is ( at, "modulo" ) ) {

		mtlx_value a = mtlx_in ( at, "in1" );
		mtlx_value b = mtlx_in ( at, "in2", 1.0f );

		return mtlx_do ( weave, mtlx_math::TAKE, a, mtlx_do ( weave, mtlx_math::TIMES, b, mtlx_do ( weave, mtlx_math::WHOLE, mtlx_do ( weave, mtlx_math::OVER, a, b ) ) ) );

	}

	mtlx_value of = mtlx_in ( at, "in" );

	if ( mtlx_kind_is ( at, "round" ) )
		return mtlx_do ( weave, mtlx_math::WHOLE, mtlx_do ( weave, mtlx_math::ADD, of, mtlx_number ( 0.5f ) ) );

	if ( mtlx_kind_is ( at, "ceil" ) )
		return mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::WHOLE, mtlx_do ( weave, mtlx_math::TIMES, of, mtlx_number ( -1.0f ) ) ), mtlx_number ( -1.0f ) );

	return mtlx_sign ( weave, of );

}

models::mtlx_value models::mtlx_growing ( const mtlx_call& at ) {

	return mtlx_do ( at.weave, mtlx_math::POWER, mtlx_number ( 2.7182818f ), mtlx_in ( at, "in" ) );

}

models::mtlx_value models::mtlx_inverse ( const mtlx_call& at ) {

	mtlx_value of = mtlx_in ( at, "in" );

	return mtlx_do ( at.weave, mtlx_math::TAKE, mtlx_in ( at, "amount", 1.0f ), of );

}

models::mtlx_value models::mtlx_clamping ( const mtlx_call& at ) {

	mtlx_value of = mtlx_in ( at, "in" );
	mtlx_value low = mtlx_in ( at, "low" );

	return mtlx_hold ( at.weave, of, low, mtlx_in ( at, "high", 1.0f ) );

}

models::mtlx_value models::mtlx_triangle ( const mtlx_call& at ) {

	mtlx_value left = mtlx_do ( at.weave, mtlx_math::LEFT, mtlx_do ( at.weave, mtlx_math::ADD, mtlx_in ( at, "in" ), mtlx_number ( 0.5f ) ) );

	return mtlx_do ( at.weave, mtlx_math::TIMES, mtlx_do ( at.weave, mtlx_math::SIZE, mtlx_do ( at.weave, mtlx_math::TAKE, left, mtlx_number ( 0.5f ) ) ), mtlx_number ( 2.0f ) );

}

models::mtlx_value models::mtlx_component ( const mtlx_call& at ) {

	mtlx_value of = mtlx_in ( at, "in" );
	mtlx_value made = mtlx_part ( at.weave, of, 0 );

	for ( int32_t i = 1; i < of.count; i++ )
		made = mtlx_do ( at.weave, mtlx_kind_is ( at, "mincomponent" ) ? mtlx_math::LEAST : mtlx_math::MOST, made, mtlx_part ( at.weave, of, i ) );

	return made;

}

models::mtlx_value models::mtlx_dots ( const mtlx_call& at ) {

	mtlx_value a = mtlx_in ( at, "in1" );
	mtlx_value b = mtlx_in ( at, "in2" );
	mtlx_value made = mtlx_dot ( at.weave, a, b );

	if ( a.count < 4 || b.count < 4 )
		return made;

	return mtlx_do ( at.weave, mtlx_math::ADD, made, mtlx_do ( at.weave, mtlx_math::TIMES, mtlx_part ( at.weave, a, 3 ), mtlx_part ( at.weave, b, 3 ) ) );

}

models::mtlx_value models::mtlx_crossing ( const mtlx_call& at ) {

	mtlx_value a = mtlx_in ( at, "in1" );
	mtlx_value b = mtlx_in ( at, "in2" );
	wire_node node;

	if ( a.fixed && b.fixed && !a.placed && !b.placed ) {

		mtlx_value parts [ 3 ];

		for ( int32_t i = 0; i < 3; i++ ) {

			int32_t next = ( i + 1 ) % 3;
			int32_t last = ( i + 2 ) % 3;

			parts [ i ] = mtlx_do ( at.weave, mtlx_math::TAKE, mtlx_do ( at.weave, mtlx_math::TIMES, mtlx_part ( at.weave, a, next ), mtlx_part ( at.weave, b, last ) ), mtlx_do ( at.weave, mtlx_math::TIMES, mtlx_part ( at.weave, a, last ), mtlx_part ( at.weave, b, next ) ) );

		}

		return mtlx_join ( at.weave, parts, 3 );

	}

	node.kind = stock::text ( "cross" );
	mtlx_give ( at.weave, node, "a", a );
	mtlx_give ( at.weave, node, "b", b );

	return mtlx_emit ( at.weave, node, "square", 3 );

}

models::mtlx_value models::mtlx_lengths ( const mtlx_call& at ) {

	mtlx_value of = mtlx_in ( at, mtlx_kind_is ( at, "distance" ) ? "in1" : "in" );

	if ( mtlx_kind_is ( at, "distance" ) )
		of = mtlx_do ( at.weave, mtlx_math::TAKE, of, mtlx_in ( at, "in2" ) );

	mtlx_value sum = mtlx_dot ( at.weave, of, of );

	if ( of.count == 4 )
		sum = mtlx_do ( at.weave, mtlx_math::ADD, sum, mtlx_do ( at.weave, mtlx_math::TIMES, mtlx_part ( at.weave, of, 3 ), mtlx_part ( at.weave, of, 3 ) ) );

	mtlx_value size = mtlx_do ( at.weave, mtlx_math::ROOT, sum );

	return mtlx_kind_is ( at, "normalize" ) ? mtlx_do ( at.weave, mtlx_math::OVER, of, size ) : size;

}

models::mtlx_value models::mtlx_turning ( const mtlx_call& at ) {

	mtlx_value of = mtlx_in ( at, "in", mtlx_pair ( 0.0f, 0.0f ) );

	return mtlx_turned ( at.weave, of, mtlx_in ( at, "amount" ) );

}

models::mtlx_value models::mtlx_turned ( mtlx_weave& weave, const mtlx_value& of, const mtlx_value& degrees ) {

	mtlx_value turns = mtlx_do ( weave, mtlx_math::TIMES, degrees, mtlx_number ( 1.0f / 360.0f ) );

	if ( mtlx_is_number ( turns, 0.0f ) )
		return of;

	mtlx_value sine = mtlx_do ( weave, mtlx_math::SINE, turns );
	mtlx_value cosine = mtlx_do ( weave, mtlx_math::COSINE, turns );
	mtlx_value x = mtlx_part ( weave, of, 0 );
	mtlx_value y = mtlx_part ( weave, of, 1 );
	mtlx_value parts [ 2 ];

	parts [ 0 ] = mtlx_do ( weave, mtlx_math::ADD, mtlx_do ( weave, mtlx_math::TIMES, x, cosine ), mtlx_do ( weave, mtlx_math::TIMES, y, sine ) );
	parts [ 1 ] = mtlx_do ( weave, mtlx_math::TAKE, mtlx_do ( weave, mtlx_math::TIMES, y, cosine ), mtlx_do ( weave, mtlx_math::TIMES, x, sine ) );

	return mtlx_join ( weave, parts, 2 );

}

models::mtlx_value models::mtlx_remapping ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	mtlx_value of = mtlx_in ( at, "in" );
	mtlx_value low = mtlx_in ( at, "inlow" );
	mtlx_value high = mtlx_in ( at, "inhigh", 1.0f );
	mtlx_value least = mtlx_in ( at, "outlow" );
	mtlx_value most = mtlx_in ( at, "outhigh", 1.0f );
	mtlx_value share = mtlx_do ( weave, mtlx_math::OVER, mtlx_do ( weave, mtlx_math::TAKE, of, low ), mtlx_do ( weave, mtlx_math::TAKE, high, low ) );

	if ( mtlx_kind_is ( at, "range" ) ) {

		mtlx_value gamma = mtlx_in ( at, "gamma", 1.0f );

		if ( !mtlx_is_number ( gamma, 1.0f ) )
			share = mtlx_signed_power ( weave, share, mtlx_do ( weave, mtlx_math::OVER, mtlx_number ( 1.0f ), gamma ) );

	}

	mtlx_value made = mtlx_do ( weave, mtlx_math::ADD, least, mtlx_do ( weave, mtlx_math::TIMES, share, mtlx_do ( weave, mtlx_math::TAKE, most, least ) ) );

	if ( mtlx_kind_is ( at, "range" ) && !mtlx_is_number ( mtlx_in ( at, "doclamp" ), 0.0f ) )
		made = mtlx_hold ( weave, made, mtlx_do ( weave, mtlx_math::LEAST, least, most ), mtlx_do ( weave, mtlx_math::MOST, least, most ) );

	return made;

}

models::mtlx_value models::mtlx_easing ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	mtlx_value of = mtlx_in ( at, "in" );
	mtlx_value low = mtlx_in ( at, "low" );
	mtlx_value high = mtlx_in ( at, "high", 1.0f );
	mtlx_value share = mtlx_hold ( weave, mtlx_do ( weave, mtlx_math::OVER, mtlx_do ( weave, mtlx_math::TAKE, of, low ), mtlx_do ( weave, mtlx_math::TAKE, high, low ) ), mtlx_number ( 0.0f ), mtlx_number ( 1.0f ) );

	return mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::TIMES, share, share ), mtlx_do ( weave, mtlx_math::TAKE, mtlx_number ( 3.0f ), mtlx_do ( weave, mtlx_math::TIMES, share, mtlx_number ( 2.0f ) ) ) );

}

models::mtlx_value models::mtlx_extracting ( const mtlx_call& at ) {

	mtlx_value of = mtlx_in ( at, "in" );
	mtlx_value index = mtlx_in ( at, "index" );

	return mtlx_part ( at.weave, of, stock::clamp ( stock::to_int32 ( index.numbers [ 0 ] ), 0, 3 ) );

}

models::mtlx_value models::mtlx_separating ( const mtlx_call& at ) {

	const char* letters = "rgbaxyzw";
	mtlx_value of = mtlx_in ( at, "in" );
	char last = at.output.empty ( ) ? 'x' : at.output [ at.output.size ( ) - 1 ];

	for ( int32_t i = 0; i < 8; i++ )
		if ( letters [ i ] == last )
			return mtlx_part ( at.weave, of, i & 3 );

	return mtlx_part ( at.weave, of, 0 );

}

models::mtlx_value models::mtlx_combining ( const mtlx_call& at ) {

	const char* names [ ] = { "in1", "in2", "in3", "in4" };
	int32_t given = mtlx_kind_is ( at, "combine2" ) ? 2 : mtlx_kind_is ( at, "combine3" ) ? 3 : 4;
	mtlx_value parts [ 4 ];
	int32_t count = 0;

	for ( int32_t i = 0; i < given; i++ ) {

		mtlx_value one = mtlx_in ( at, names [ i ] );

		for ( int32_t part = 0; part < one.count && count < 4; part++ )
			parts [ count++ ] = mtlx_part ( at.weave, one, part );

	}

	return mtlx_join ( at.weave, parts, count );

}

models::mtlx_value models::mtlx_converting ( const mtlx_call& at ) {

	return mtlx_sized ( at.weave, mtlx_in ( at, "in" ), mtlx_width ( at.of.type ) );

}

models::mtlx_value models::mtlx_swizzling ( const mtlx_call& at ) {

	return mtlx_swizzle ( at.weave, mtlx_in ( at, "in" ), mtlx_settle ( at.weave, at.frame, at.of, "channels" ).value );

}

models::mtlx_value models::mtlx_passing ( const mtlx_call& at ) {

	return mtlx_in ( at, mtlx_kind_is ( at, "constant" ) ? "value" : "in" );

}
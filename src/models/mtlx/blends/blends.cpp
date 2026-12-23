#include "models/mtlx/blends/blends.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

models::mtlx_value models::mtlx_mixing ( const mtlx_call& at ) {

	mtlx_value over = mtlx_in ( at, "fg" );
	mtlx_value under = mtlx_in ( at, "bg" );

	return mtlx_mix ( at.weave, under, over, mtlx_in ( at, "mix" ) );

}

models::mtlx_value models::mtlx_blending ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	mtlx_value over = mtlx_in ( at, "fg" );
	mtlx_value under = mtlx_in ( at, "bg" );
	mtlx_value one = mtlx_number ( 1.0f );
	mtlx_value made;

	if ( mtlx_kind_is ( at, "plus" ) ) {

		made = mtlx_do ( weave, mtlx_math::ADD, under, over );

	} else if ( mtlx_kind_is ( at, "minus" ) ) {

		made = mtlx_do ( weave, mtlx_math::TAKE, under, over );

	} else if ( mtlx_kind_is ( at, "difference" ) ) {

		made = mtlx_do ( weave, mtlx_math::SIZE, mtlx_do ( weave, mtlx_math::TAKE, under, over ) );

	} else if ( mtlx_kind_is ( at, "burn" ) ) {

		made = mtlx_do ( weave, mtlx_math::TAKE, one, mtlx_do ( weave, mtlx_math::OVER, mtlx_do ( weave, mtlx_math::TAKE, one, under ), over ) );

	} else if ( mtlx_kind_is ( at, "dodge" ) ) {

		made = mtlx_do ( weave, mtlx_math::OVER, under, mtlx_do ( weave, mtlx_math::TAKE, one, over ) );

	} else {

		mtlx_value light = mtlx_do ( weave, mtlx_math::TAKE, one, mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::TAKE, one, over ), mtlx_do ( weave, mtlx_math::TAKE, one, under ) ) );

		made = light;

		if ( mtlx_kind_is ( at, "overlay" ) ) {

			mtlx_value two = mtlx_number ( 2.0f );
			mtlx_value dark = mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::TIMES, over, under ), two );
			mtlx_value bright = mtlx_do ( weave, mtlx_math::TAKE, one, mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::TAKE, one, over ), mtlx_do ( weave, mtlx_math::TAKE, one, under ) ), two ) );

			made = mtlx_mix ( weave, dark, bright, mtlx_do ( weave, mtlx_math::ABOVE, under, mtlx_number ( 0.5f ) ) );

		}

	}

	return mtlx_mix ( weave, under, made, mtlx_in ( at, "mix", 1.0f ) );

}

models::mtlx_value models::mtlx_masking ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	mtlx_value of = mtlx_in ( at, "in" );

	if ( mtlx_kind_is ( at, "inside" ) )
		return mtlx_do ( weave, mtlx_math::TIMES, of, mtlx_in ( at, "mask", 1.0f ) );

	if ( mtlx_kind_is ( at, "outside" ) )
		return mtlx_do ( weave, mtlx_math::TIMES, of, mtlx_do ( weave, mtlx_math::TAKE, mtlx_number ( 1.0f ), mtlx_in ( at, "mask", 1.0f ) ) );

	mtlx_value alpha = mtlx_part ( weave, of, 3 );
	mtlx_value three = mtlx_do ( weave, mtlx_kind_is ( at, "premult" ) ? mtlx_math::TIMES : mtlx_math::OVER, mtlx_sized ( weave, of, 3 ), alpha );
	mtlx_value parts [ 4 ];

	for ( int32_t i = 0; i < 4; i++ )
		parts [ i ] = i < 3 ? mtlx_part ( weave, three, i ) : alpha;

	return mtlx_join ( weave, parts, 4 );

}

models::mtlx_value models::mtlx_covering ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	mtlx_value none = mtlx_numbers ( 0.0f, 0.0f, 0.0f, 0.0f );
	mtlx_value over = mtlx_in ( at, "fg", none );
	mtlx_value under = mtlx_in ( at, "bg", none );
	mtlx_value front = mtlx_part ( weave, over, 3 );
	mtlx_value back = mtlx_part ( weave, under, 3 );
	mtlx_value one = mtlx_number ( 1.0f );
	mtlx_value open = mtlx_do ( weave, mtlx_math::TAKE, one, front );
	mtlx_value made;

	if ( mtlx_kind_is ( at, "in" ) ) {

		made = mtlx_do ( weave, mtlx_math::TIMES, over, back );

	} else if ( mtlx_kind_is ( at, "out" ) ) {

		made = mtlx_do ( weave, mtlx_math::TIMES, over, mtlx_do ( weave, mtlx_math::TAKE, one, back ) );

	} else if ( mtlx_kind_is ( at, "mask" ) ) {

		made = mtlx_do ( weave, mtlx_math::TIMES, under, front );

	} else if ( mtlx_kind_is ( at, "matte" ) ) {

		mtlx_value three = mtlx_mix ( weave, mtlx_sized ( weave, under, 3 ), mtlx_sized ( weave, over, 3 ), front );
		mtlx_value parts [ 4 ];

		for ( int32_t i = 0; i < 3; i++ )
			parts [ i ] = mtlx_part ( weave, three, i );

		parts [ 3 ] = mtlx_do ( weave, mtlx_math::ADD, front, mtlx_do ( weave, mtlx_math::TIMES, back, open ) );
		made = mtlx_join ( weave, parts, 4 );

	} else if ( mtlx_kind_is ( at, "disjointover" ) ) {

		mtlx_value share = mtlx_do ( weave, mtlx_math::LEAST, mtlx_do ( weave, mtlx_math::OVER, open, back ), one );

		made = mtlx_do ( weave, mtlx_math::ADD, over, mtlx_do ( weave, mtlx_math::TIMES, under, share ) );

	} else {

		made = mtlx_do ( weave, mtlx_math::ADD, over, mtlx_do ( weave, mtlx_math::TIMES, under, open ) );

	}

	return mtlx_mix ( weave, under, made, mtlx_in ( at, "mix", 1.0f ) );

}

models::mtlx_value models::mtlx_choosing ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	mtlx_value first = mtlx_in ( at, "value1", 1.0f );
	mtlx_value second = mtlx_in ( at, "value2" );
	mtlx_value above = mtlx_do ( weave, mtlx_math::ABOVE, first, second );
	mtlx_value below = mtlx_do ( weave, mtlx_math::ABOVE, second, first );
	mtlx_value share = above;

	if ( mtlx_kind_is ( at, "ifgreater" ) )
		share = mtlx_do ( weave, mtlx_math::TAKE, mtlx_number ( 1.0f ), below );
	else if ( mtlx_kind_is ( at, "ifequal" ) )
		share = mtlx_do ( weave, mtlx_math::TIMES, above, below );

	mtlx_value yes = mtlx_in ( at, "in1" );

	return mtlx_mix ( weave, mtlx_in ( at, "in2" ), yes, share );

}

models::mtlx_value models::mtlx_picking ( const mtlx_call& at ) {

	const char* names [ ] = { "in1", "in2", "in3", "in4", "in5", "in6", "in7", "in8", "in9", "in10" };
	mtlx_weave& weave = at.weave;
	mtlx_value which = mtlx_in ( at, "which" );

	if ( which.fixed && !which.placed )
		return mtlx_sized ( weave, mtlx_in ( at, names [ stock::clamp ( stock::floor_to_int32 ( which.numbers [ 0 ] ), 0, 9 ) ] ), mtlx_width ( at.of.type ) );

	mtlx_value made = mtlx_sized ( weave, mtlx_in ( at, names [ 0 ] ), mtlx_width ( at.of.type ) );

	for ( int32_t i = 1; i < 10; i++ )
		if ( mtlx_input_find ( at.of.inputs, names [ i ] ) )
			made = mtlx_mix ( weave, made, mtlx_in ( at, names [ i ] ), mtlx_do ( weave, mtlx_math::ABOVE, which, mtlx_number ( static_cast < float > ( i ) ) ) );

	return made;

}
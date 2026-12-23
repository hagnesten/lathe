#include "models/mtlx/colors/colors.h"

models::mtlx_value models::mtlx_contrast ( const mtlx_call& at ) {

	mtlx_value of = mtlx_in ( at, "in" );
	mtlx_value amount = mtlx_in ( at, "amount", 1.0f );
	mtlx_value pivot = mtlx_in ( at, "pivot", 0.5f );

	return mtlx_do ( at.weave, mtlx_math::ADD, mtlx_do ( at.weave, mtlx_math::TIMES, mtlx_do ( at.weave, mtlx_math::TAKE, of, pivot ), amount ), pivot );

}

models::mtlx_value models::mtlx_gray ( const mtlx_call& at ) {

	mtlx_value of = mtlx_in ( at, "in", mtlx_numbers ( 0.0f, 0.0f, 0.0f ) );
	mtlx_value gray = mtlx_dot ( at.weave, of, mtlx_in ( at, "lumacoeffs", mtlx_numbers ( 0.2722287f, 0.6740818f, 0.0536895f ) ) );
	mtlx_value three = mtlx_kind_is ( at, "luminance" ) ? mtlx_sized ( at.weave, gray, 3 ) : mtlx_mix ( at.weave, mtlx_sized ( at.weave, gray, 3 ), mtlx_sized ( at.weave, of, 3 ), mtlx_in ( at, "amount", 1.0f ) );

	if ( of.count < 4 )
		return three;

	mtlx_value parts [ 4 ];

	for ( int32_t i = 0; i < 4; i++ )
		parts [ i ] = mtlx_part ( at.weave, i < 3 ? three : of, i );

	return mtlx_join ( at.weave, parts, 4 );

}

models::mtlx_value models::mtlx_to_hue ( mtlx_weave& weave, const mtlx_value& of ) {

	mtlx_value red = mtlx_part ( weave, of, 0 );
	mtlx_value green = mtlx_part ( weave, of, 1 );
	mtlx_value blue = mtlx_part ( weave, of, 2 );
	mtlx_value greener = mtlx_do ( weave, mtlx_math::ABOVE, green, blue );
	mtlx_value first = mtlx_do ( weave, mtlx_math::MOST, green, blue );
	mtlx_value second = mtlx_do ( weave, mtlx_math::LEAST, green, blue );
	mtlx_value redder = mtlx_do ( weave, mtlx_math::ABOVE, red, first );
	mtlx_value most = mtlx_do ( weave, mtlx_math::MOST, red, first );
	mtlx_value least = mtlx_do ( weave, mtlx_math::LEAST, red, second );
	mtlx_value room = mtlx_do ( weave, mtlx_math::TAKE, most, least );
	mtlx_value sixth = mtlx_do ( weave, mtlx_math::TIMES, room, mtlx_number ( 6.0f ) );
	mtlx_value from_red = mtlx_do ( weave, mtlx_math::OVER, mtlx_do ( weave, mtlx_math::TAKE, green, blue ), sixth );
	mtlx_value from_green = mtlx_do ( weave, mtlx_math::ADD, mtlx_do ( weave, mtlx_math::OVER, mtlx_do ( weave, mtlx_math::TAKE, blue, red ), sixth ), mtlx_number ( 1.0f / 3.0f ) );
	mtlx_value from_blue = mtlx_do ( weave, mtlx_math::ADD, mtlx_do ( weave, mtlx_math::OVER, mtlx_do ( weave, mtlx_math::TAKE, red, green ), sixth ), mtlx_number ( 2.0f / 3.0f ) );
	mtlx_value parts [ 4 ];

	parts [ 0 ] = mtlx_do ( weave, mtlx_math::LEFT, mtlx_mix ( weave, mtlx_mix ( weave, from_blue, from_green, greener ), from_red, redder ) );
	parts [ 1 ] = mtlx_do ( weave, mtlx_math::OVER, room, most );
	parts [ 2 ] = most;
	parts [ 3 ] = mtlx_part ( weave, of, 3 );

	return mtlx_join ( weave, parts, of.count == 4 ? 4 : 3 );

}

models::mtlx_value models::mtlx_from_hue ( mtlx_weave& weave, const mtlx_value& of ) {

	const float turns [ 3 ] = { 0.0f, 2.0f / 3.0f, 1.0f / 3.0f };
	mtlx_value hue = mtlx_part ( weave, of, 0 );
	mtlx_value amount = mtlx_part ( weave, of, 1 );
	mtlx_value bright = mtlx_part ( weave, of, 2 );
	mtlx_value parts [ 4 ];

	for ( int32_t i = 0; i < 3; i++ ) {

		mtlx_value along = mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::LEFT, mtlx_do ( weave, mtlx_math::ADD, hue, mtlx_number ( turns [ i ] ) ) ), mtlx_number ( 6.0f ) );
		mtlx_value full = mtlx_hold ( weave, mtlx_do ( weave, mtlx_math::TAKE, mtlx_do ( weave, mtlx_math::SIZE, mtlx_do ( weave, mtlx_math::TAKE, along, mtlx_number ( 3.0f ) ) ), mtlx_number ( 1.0f ) ), mtlx_number ( 0.0f ), mtlx_number ( 1.0f ) );

		parts [ i ] = mtlx_do ( weave, mtlx_math::TIMES, mtlx_mix ( weave, mtlx_number ( 1.0f ), full, amount ), bright );

	}

	parts [ 3 ] = mtlx_part ( weave, of, 3 );

	return mtlx_join ( weave, parts, of.count == 4 ? 4 : 3 );

}

models::mtlx_value models::mtlx_hues ( const mtlx_call& at ) {

	mtlx_weave& weave = at.weave;
	mtlx_value of = mtlx_in ( at, "in", mtlx_numbers ( 0.0f, 0.0f, 0.0f ) );

	if ( mtlx_kind_is ( at, "rgbtohsv" ) )
		return mtlx_to_hue ( weave, of );

	if ( mtlx_kind_is ( at, "hsvtorgb" ) )
		return mtlx_from_hue ( weave, of );

	mtlx_value amount = mtlx_in ( at, "amount", mtlx_numbers ( 0.0f, 1.0f, 1.0f ) );
	mtlx_value hue = mtlx_to_hue ( weave, of );
	mtlx_value parts [ 4 ];

	parts [ 0 ] = mtlx_do ( weave, mtlx_math::ADD, mtlx_part ( weave, hue, 0 ), mtlx_part ( weave, amount, 0 ) );
	parts [ 1 ] = mtlx_do ( weave, mtlx_math::TIMES, mtlx_part ( weave, hue, 1 ), mtlx_part ( weave, amount, 1 ) );
	parts [ 2 ] = mtlx_do ( weave, mtlx_math::TIMES, mtlx_part ( weave, hue, 2 ), mtlx_part ( weave, amount, 2 ) );
	parts [ 3 ] = mtlx_part ( weave, of, 3 );

	return mtlx_from_hue ( weave, mtlx_join ( weave, parts, of.count == 4 ? 4 : 3 ) );

}
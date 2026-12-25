#include "graphics/vistas/vistas.h"
#include "image/transfer/transfer.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

bool graphics::vistas_take ( const stock::lines_document& from, int32_t line, int32_t piece, vista& into ) {

	float one = 0.0f;

	if ( stock::lines_word_is ( from, line, 1, "camera_3d.field_y" ) && vistas_first ( piece, into.seat.piece ) ) {

		if ( vistas_numbers ( from, line, &one, 1 ) && one > 1.0f && one < 179.0f )
			into.seat.field = one;

	} else if ( stock::lines_word_is ( from, line, 1, "camera_3d.near" ) && vistas_first ( piece, into.seat.piece ) ) {

		if ( vistas_numbers ( from, line, &one, 1 ) && one > 0.0f )
			into.seat.near = one;

	} else if ( stock::lines_word_is ( from, line, 1, "camera_3d.height" ) && vistas_first ( piece, into.seat.piece ) )
		vistas_numbers ( from, line, &into.seat.height, 1 );
	else if ( stock::lines_word_is ( from, line, 1, "camera_3d.shift" ) && vistas_first ( piece, into.seat.piece ) )
		vistas_numbers ( from, line, into.seat.shift, 2 );
	else if ( stock::lines_word_is ( from, line, 1, "camera_3d.background" ) && vistas_first ( piece, into.seat.piece ) )
		vistas_numbers ( from, line, into.seat.behind, 4 );
	else if ( stock::lines_word_is ( from, line, 1, "camera_2d.height" ) && vistas_first ( piece, into.level.piece ) ) {

		if ( vistas_numbers ( from, line, &one, 1 ) && one > 0.0f )
			into.level.height = one;

	} else if ( stock::lines_word_is ( from, line, 1, "camera_2d.background" ) && vistas_first ( piece, into.level.piece ) )
		vistas_numbers ( from, line, into.level.behind, 4 );
	else if ( stock::lines_word_is ( from, line, 1, "sky_3d.top" ) && vistas_first ( piece, into.sky.piece ) )
		vistas_numbers ( from, line, into.sky.top, 4 );
	else if ( stock::lines_word_is ( from, line, 1, "sky_3d.horizon" ) && vistas_first ( piece, into.sky.piece ) )
		vistas_numbers ( from, line, into.sky.horizon, 4 );
	else if ( stock::lines_word_is ( from, line, 1, "sky_3d.ground" ) && vistas_first ( piece, into.sky.piece ) )
		vistas_numbers ( from, line, into.sky.ground, 4 );
	else if ( stock::lines_word_is ( from, line, 1, "sky_3d.intensity" ) && vistas_first ( piece, into.sky.piece ) )
		vistas_numbers ( from, line, &into.sky.intensity, 1 );
	else if ( stock::lines_word_is ( from, line, 1, "light_3d.kind" ) && vistas_numbers ( from, line, &one, 1 ) && one == 0.0f )
		vistas_first ( piece, into.sun );
	else
		return false;

	return true;

}

bool graphics::vistas_first ( int32_t piece, int32_t& kept ) {

	if ( kept < 0 )
		kept = piece;

	return kept == piece;

}

bool graphics::vistas_numbers ( const stock::lines_document& from, int32_t line, float* out, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const stock::lines_token* one = stock::lines_token_at ( from, line, i + 2 );

		if ( !one || one->kind != stock::lines_kind::NUMBER || !stock::is_finite ( static_cast < float > ( one->number ) ) )
			return false;

	}

	for ( int32_t i = 0; i < count; i++ )
		out [ i ] = static_cast < float > ( stock::lines_token_at ( from, line, i + 2 )->number );

	return true;

}

void graphics::vistas_sit ( const stock::transform& place, vista& into ) {

	into.from = place.position;
	into.turn = place.rotation;
	into.toward = into.way == vista_way::LEVEL ? stock::vector3 { 0.0f, 0.0f, 1.0f } : stock::rotate ( place.rotation, stock::vector3 { 0.0f, 0.0f, 1.0f } );

}

stock::vector3 graphics::vistas_seen ( const vista& view, const stock::vector3& at ) {

	stock::vector3 away = at - view.from;

	return view.way == vista_way::LEVEL ? stock::vector3 { away.x, away.y, 1.0f } : stock::rotate ( stock::conjugate ( view.turn ), away ) * stock::vector3 { 1.0f, 1.0f, -1.0f };

}

float graphics::vistas_slope ( const vista_seat& seat ) {

	return seat.height > 0.0f ? seat.height * 0.5f : stock::tan ( seat.field * stock::pi_float / 360.0f );

}

int32_t graphics::vistas_cut ( const vista& view, const vista_corner* const ( &corners ) [ 3 ], vista_corner* out ) {

	const vista_seat& seat = view.way == vista_way::LEVEL ? view.level : view.seat;
	float down = vistas_slope ( seat );
	float across = down * VISTAS_ACROSS / VISTAS_DOWN;
	float deep = seat.height > 0.0f ? 0.0f : 1.0f;
	float flat = 1.0f - deep;
	float left = -2.0f * seat.shift [ 0 ] * across;
	float low = -2.0f * seat.shift [ 1 ] * down;
	const float sides [ VISTAS_SIDES ] [ 4 ] = {
		{ 0.0f, 0.0f, 1.0f, -seat.near },
		{ 1.0f, 0.0f, ( across + left ) * deep, ( across + left ) * flat },
		{ -1.0f, 0.0f, ( across - left ) * deep, ( across - left ) * flat },
		{ 0.0f, 1.0f, ( down + low ) * deep, ( down + low ) * flat },
		{ 0.0f, -1.0f, ( down - low ) * deep, ( down - low ) * flat }
	};
	vista_corner kept [ VISTAS_CORNERS_MOST ];
	int32_t count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = *corners [ i ];

	for ( const float ( &side ) [ 4 ] : sides ) {

		int32_t made = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			const vista_corner& here = out [ i ];
			const vista_corner& next = out [ ( i + 1 ) % count ];
			float a = here.at.x * side [ 0 ] + here.at.y * side [ 1 ] + here.at.z * side [ 2 ] + side [ 3 ];
			float b = next.at.x * side [ 0 ] + next.at.y * side [ 1 ] + next.at.z * side [ 2 ] + side [ 3 ];

			if ( a >= 0.0f && made < VISTAS_CORNERS_MOST )
				kept [ made++ ] = here;

			if ( ( a >= 0.0f ) != ( b >= 0.0f ) && made < VISTAS_CORNERS_MOST )
				kept [ made++ ] = vistas_between ( here, next, a / ( a - b ) );

		}

		count = made;

		for ( int32_t i = 0; i < count; i++ )
			out [ i ] = kept [ i ];

		if ( count < 3 )
			return 0;

	}

	return count;

}

graphics::vista_corner graphics::vistas_between ( const vista_corner& a, const vista_corner& b, float share ) {

	vista_corner made;

	made.at = a.at + ( b.at - a.at ) * share;
	made.normal = a.normal + ( b.normal - a.normal ) * share;
	made.uv [ 0 ] = a.uv [ 0 ] + ( b.uv [ 0 ] - a.uv [ 0 ] ) * share;
	made.uv [ 1 ] = a.uv [ 1 ] + ( b.uv [ 1 ] - a.uv [ 1 ] ) * share;
	made.tint = a.tint + ( b.tint - a.tint ) * share;

	return made;

}

void graphics::vistas_project ( const vista& view, int32_t side, vista_corner& one ) {

	const vista_seat& seat = view.way == vista_way::LEVEL ? view.level : view.seat;
	float half = static_cast < float > ( side ) * 0.5f;
	float rows = static_cast < float > ( side ) * VISTAS_DOWN / VISTAS_ACROSS;
	float scale = rows * 0.5f / vistas_slope ( seat );
	float close = seat.height > 0.0f ? 1.0f : 1.0f / one.at.z;

	one.at = { half + one.at.x * close * scale - seat.shift [ 0 ] * static_cast < float > ( side ), half - one.at.y * close * scale + seat.shift [ 1 ] * rows, seat.height > 0.0f ? -one.at.z : close };

	if ( seat.height > 0.0f )
		return;

	one.normal = one.normal * close;
	one.uv [ 0 ] *= close;
	one.uv [ 1 ] *= close;
	one.tint = one.tint * close;

}

void graphics::vistas_behind ( const vista& view, float across, float down, float* out ) {

	const vista_seat& seat = view.way == vista_way::LEVEL ? view.level : view.seat;
	float slope = vistas_slope ( seat );

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = static_cast < float > ( image::srgb_to_linear ( static_cast < double > ( stock::clamp ( seat.behind [ k ], 0.0f, 1.0f ) ) ) );

	out [ 3 ] = view.way == vista_way::LEVEL ? stock::clamp ( seat.behind [ 3 ], 0.0f, 1.0f ) : 1.0f;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] *= out [ 3 ];

	if ( view.way != vista_way::SEAT || view.sky.piece < 0 || seat.height > 0.0f )
		return;

	stock::vector3 ray = stock::normalize ( stock::rotate ( view.turn, stock::vector3 { ( across + seat.shift [ 0 ] * 2.0f ) * slope * VISTAS_ACROSS / VISTAS_DOWN, ( down + seat.shift [ 1 ] * 2.0f ) * slope, -1.0f } ) );
	const float* far = ray.y >= 0.0f ? view.sky.top : view.sky.ground;
	float share = stock::sqrt ( stock::abs ( ray.y ) );

	for ( int32_t k = 0; k < 3; k++ ) {

		float shown = view.sky.horizon [ k ] + ( far [ k ] - view.sky.horizon [ k ] ) * share;

		out [ k ] = stock::clamp ( static_cast < float > ( image::srgb_to_linear ( static_cast < double > ( stock::clamp ( shown, 0.0f, 1.0f ) ) ) ) * view.sky.intensity, 0.0f, 1.0f );

	}

}
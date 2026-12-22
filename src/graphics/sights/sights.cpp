#include "graphics/sights/sights.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

bool graphics::sights_seen ( const picture_sight& one ) {

	return one.left < one.right && one.top < one.bottom;

}

void graphics::sights_join ( picture_sight& into, const picture_sight& other ) {

	into.left = stock::min ( into.left, other.left );
	into.top = stock::min ( into.top, other.top );
	into.right = stock::max ( into.right, other.right );
	into.bottom = stock::max ( into.bottom, other.bottom );
	into.across = stock::max ( into.across, other.across );
	into.down = stock::max ( into.down, other.down );

}

void graphics::sights_whole ( picture_sight& into, float across, float down ) {

	picture_sight whole;

	whole.left = 0.0f;
	whole.top = 0.0f;
	whole.right = 1.0f;
	whole.bottom = 1.0f;
	whole.across = across;
	whole.down = down;
	sights_join ( into, whole );

}

float graphics::sights_beyond ( const sight_corner& one, int32_t side ) {

	const float far [ 5 ] = { one.w - SIGHTS_NEAR, one.w + one.x, one.w - one.x, one.w + one.y, one.w - one.y };

	return far [ side ];

}

int32_t graphics::sights_cut ( const sight_corner* from, int32_t count, int32_t side, sight_corner* out ) {

	int32_t made = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		const sight_corner& a = from [ i ];
		const sight_corner& b = from [ ( i + 1 ) % count ];
		float here = sights_beyond ( a, side );
		float next = sights_beyond ( b, side );

		if ( here >= 0.0f && made < SIGHTS_CORNERS_MOST )
			out [ made++ ] = a;

		if ( here >= 0.0f == next >= 0.0f || made >= SIGHTS_CORNERS_MOST )
			continue;

		float t = here / ( here - next );

		out [ made++ ] = sight_corner { a.x + ( b.x - a.x ) * t, a.y + ( b.y - a.y ) * t, a.w + ( b.w - a.w ) * t, a.u + ( b.u - a.u ) * t, a.v + ( b.v - a.v ) * t };

	}

	return made;

}

void graphics::sights_measure ( picture_sight& into, const sight_corner& a, const sight_corner& b, const sight_corner& c, float width, float height ) {

	float bx = ( b.x / b.w - a.x / a.w ) * width * 0.5f;
	float by = ( b.y / b.w - a.y / a.w ) * height * 0.5f;
	float cx = ( c.x / c.w - a.x / a.w ) * width * 0.5f;
	float cy = ( c.y / c.w - a.y / a.w ) * height * 0.5f;
	float bu = b.u - a.u;
	float bv = b.v - a.v;
	float cu = c.u - a.u;
	float cv = c.v - a.v;
	float area = bu * cv - cu * bv;

	if ( stock::abs ( area ) < SIGHTS_LEAST )
		return;

	float across_x = ( bx * cv - cx * bv ) / area;
	float across_y = ( by * cv - cy * bv ) / area;
	float down_x = ( cx * bu - bx * cu ) / area;
	float down_y = ( cy * bu - by * cu ) / area;

	into.across = stock::max ( into.across, stock::sqrt ( across_x * across_x + across_y * across_y ) );
	into.down = stock::max ( into.down, stock::sqrt ( down_x * down_x + down_y * down_y ) );

}

void graphics::sights_polygon ( picture_sight& into, const sight_corner* corners, int32_t count, float width, float height ) {

	sight_corner held [ 2 ] [ SIGHTS_CORNERS_MOST ];
	picture_sight made;
	int32_t now = 0;

	count = stock::min ( count, SIGHTS_CORNERS_MOST );

	for ( int32_t i = 0; i < count; i++ )
		held [ 0 ] [ i ] = corners [ i ];

	for ( int32_t side = 0; side < 5 && count > 0; side++, now ^= 1 )
		count = sights_cut ( held [ now ], count, side, held [ now ^ 1 ] );

	for ( int32_t i = 0; i < count; i++ ) {

		const sight_corner& a = held [ now ] [ i ];

		made.left = stock::min ( made.left, a.u );
		made.top = stock::min ( made.top, a.v );
		made.right = stock::max ( made.right, a.u );
		made.bottom = stock::max ( made.bottom, a.v );

		if ( i > 1 )
			sights_measure ( made, held [ now ] [ 0 ], held [ now ] [ i - 1 ], a, width, height );

	}

	if ( count > 2 && sights_seen ( made ) )
		sights_join ( into, made );

}

void graphics::sights_sprite ( picture_sight& into, const sprite& one, const float* window, const int32_t* clip ) {

	const float ends [ 4 ] [ 2 ] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
	float width = static_cast < float > ( stock::max ( clip [ 2 ], 1 ) );
	float height = static_cast < float > ( stock::max ( clip [ 3 ], 1 ) );
	float c = stock::cos ( one.angle );
	float s = stock::sin ( one.angle );
	sight_corner corners [ 4 ];

	for ( int32_t i = 0; i < 4; i++ ) {

		float x = ( ends [ i ] [ 0 ] - one.pivot [ 0 ] ) * one.size [ 0 ];
		float y = ( ends [ i ] [ 1 ] - one.pivot [ 1 ] ) * one.size [ 1 ];

		corners [ i ].x = ( one.position [ 0 ] + x * c - y * s - static_cast < float > ( clip [ 0 ] ) ) / width * 2.0f - 1.0f;
		corners [ i ].y = ( one.position [ 1 ] + x * s + y * c - static_cast < float > ( clip [ 1 ] ) ) / height * 2.0f - 1.0f;
		corners [ i ].u = window [ 0 ] + window [ 2 ] * ( one.flip_x ? 1.0f - ends [ i ] [ 0 ] : ends [ i ] [ 0 ] );
		corners [ i ].v = window [ 1 ] + window [ 3 ] * ( one.flip_y ? 1.0f - ends [ i ] [ 1 ] : ends [ i ] [ 1 ] );

	}

	sights_polygon ( into, corners, 4, width, height );

}

void graphics::sights_card ( picture_sight& into, const float* model, const float* view_projection, float width, float height ) {

	const float ends [ 4 ] [ 2 ] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
	sight_corner corners [ 4 ];

	for ( int32_t i = 0; i < 4; i++ ) {

		float at [ 4 ] = { };
		float out [ 4 ] = { };

		for ( int32_t k = 0; k < 4; k++ )
			at [ k ] = model [ k ] * ( ends [ i ] [ 0 ] - 0.5f ) + model [ 4 + k ] * ( 0.5f - ends [ i ] [ 1 ] ) + model [ 12 + k ];

		for ( int32_t k = 0; k < 4; k++ )
			out [ k ] = view_projection [ k ] * at [ 0 ] + view_projection [ 4 + k ] * at [ 1 ] + view_projection [ 8 + k ] * at [ 2 ] + view_projection [ 12 + k ] * at [ 3 ];

		corners [ i ] = sight_corner { out [ 0 ], out [ 1 ], out [ 3 ], ends [ i ] [ 0 ], ends [ i ] [ 1 ] };

	}

	sights_polygon ( into, corners, 4, width, height );

}
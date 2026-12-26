#include "graphics/splats/sketching/sketching.h"
#include "graphics/splats/ordering/ordering.h"
#include "image/transfer/transfer.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"

bool graphics::sketching_view ( const models::splat_cloud& cloud, int32_t side, sketch_view& out ) {

	float low [ 2 ] = { stock::float_most, stock::float_most };
	float high [ 2 ] = { -stock::float_most, -stock::float_most };

	out.toward = stock::normalize ( stock::vector3 { 0.55f, 0.45f, 1.0f } );
	out.right = stock::normalize ( stock::cross ( stock::vector3 { 0.0f, 1.0f, 0.0f }, out.toward ) );
	out.up = stock::cross ( out.toward, out.right );
	out.side = side;

	for ( int32_t corner = 0; corner < 8; corner++ ) {

		stock::vector3 at = { corner & 1 ? cloud.high.x : cloud.low.x, corner & 2 ? cloud.high.y : cloud.low.y, corner & 4 ? cloud.high.z : cloud.low.z };
		const float seen [ 2 ] = { stock::dot ( at, out.right ), stock::dot ( at, out.up ) };

		for ( int32_t a = 0; a < 2; a++ ) {

			low [ a ] = stock::min ( low [ a ], seen [ a ] );
			high [ a ] = stock::max ( high [ a ], seen [ a ] );

		}

	}

	float size = stock::max ( high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ] );

	if ( !( size > 0.0f ) )
		size = stock::max ( cloud.spacing, 1.0f );

	if ( !stock::is_finite ( size ) )
		return false;

	out.scale = static_cast < float > ( side ) * SKETCHING_EDGE / size;

	for ( int32_t a = 0; a < 2; a++ )
		out.middle [ a ] = ( low [ a ] + high [ a ] ) * 0.5f;

	return true;

}

bool graphics::sketching_draw ( const models::splat_cloud& cloud, int32_t side, image::picture& out ) {

	sketch_view view;
	stock::list < float > places;
	stock::list < float > into;
	stock::list < uint32_t > order;
	int32_t step = cloud.dots.count ( ) / SKETCHING_DOTS_MOST + 1;

	if ( side <= 0 || cloud.dots.empty ( ) || !sketching_view ( cloud, side * SKETCHING_FINER, view ) )
		return false;

	view.wider = stock::sqrt ( static_cast < float > ( step ) );

	for ( int32_t i = 0; i < cloud.dots.count ( ); i += step )
		places.add ( cloud.dots [ i ].place, 3 );

	const float toward [ 3 ] = { -view.toward.x, -view.toward.y, -view.toward.z };

	order.resize ( places.count ( ) / 3 );
	ordering_far_first ( places.data ( ), order.count ( ), toward, order.data ( ) );
	into.fill ( view.side * view.side * 4, 0.0f );

	for ( uint32_t which : order )
		sketching_dot ( cloud, cloud.dots [ static_cast < int32_t > ( which ) * step ], view, into );

	return sketching_settle ( into, side, out );

}

void graphics::sketching_dot ( const models::splat_cloud& cloud, const models::cloud_dot& dot, const sketch_view& view, stock::list < float >& into ) {

	bool points = cloud.kind == models::cloud_kind::POINTS;
	stock::vector3 at = { dot.place [ 0 ], dot.place [ 1 ], dot.place [ 2 ] };
	float half = static_cast < float > ( view.side ) * 0.5f;
	float x = half + ( stock::dot ( at, view.right ) - view.middle [ 0 ] ) * view.scale;
	float y = half - ( stock::dot ( at, view.up ) - view.middle [ 1 ] ) * view.scale;
	float xx = SKETCHING_SOFT;
	float yy = SKETCHING_SOFT;
	float xy = 0.0f;
	float alpha = points ? 1.0f : stock::min ( stock::half_to_float ( dot.alpha ), 1.0f );
	float color [ 3 ] = { };

	if ( points ) {

		float wide = cloud.spacing * view.scale * view.wider * 0.5f;

		xx += wide * wide;
		yy += wide * wide;

	} else {

		stock::quaternion turn = models::cloud_turn_open ( dot.turn );

		for ( int32_t a = 0; a < 3; a++ ) {

			float size = stock::half_to_float ( dot.size [ a ] ) * view.scale * view.wider;
			stock::vector3 along = stock::rotate ( turn, stock::vector3 { a == 0 ? size : 0.0f, a == 1 ? size : 0.0f, a == 2 ? size : 0.0f } );
			float across = stock::dot ( along, view.right );
			float down = -stock::dot ( along, view.up );

			xx += across * across;
			yy += down * down;
			xy += across * down;

		}

	}

	float whole = xx * yy - xy * xy;

	if ( !( whole > 0.0f ) || !stock::is_finite ( whole ) || !stock::is_finite ( x ) || !stock::is_finite ( y ) )
		return;

	for ( int32_t c = 0; c < 3; c++ )
		color [ c ] = stock::clamp ( stock::half_to_float ( dot.color [ c ] ), 0.0f, 1.0f );

	float edge = static_cast < float > ( view.side );
	float reach_x = stock::sqrt ( xx * SKETCHING_REACH );
	float reach_y = stock::sqrt ( yy * SKETCHING_REACH );
	int32_t left = static_cast < int32_t > ( stock::clamp ( stock::floor ( x - reach_x ), 0.0f, edge ) );
	int32_t right = static_cast < int32_t > ( stock::clamp ( stock::ceil ( x + reach_x ), 0.0f, edge ) );
	int32_t top = static_cast < int32_t > ( stock::clamp ( stock::floor ( y - reach_y ), 0.0f, edge ) );
	int32_t bottom = static_cast < int32_t > ( stock::clamp ( stock::ceil ( y + reach_y ), 0.0f, edge ) );

	for ( int32_t row = top; row < bottom; row++ ) {

		for ( int32_t column = left; column < right; column++ ) {

			float dx = static_cast < float > ( column ) + 0.5f - x;
			float dy = static_cast < float > ( row ) + 0.5f - y;
			float far = ( dx * dx * yy + dy * dy * xx - 2.0f * dx * dy * xy ) / whole;

			if ( far > SKETCHING_REACH )
				continue;

			float cover = alpha * stock::exp ( -0.5f * far );
			float* under = into.data ( ) + ( row * view.side + column ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				under [ c ] = under [ c ] * ( 1.0f - cover ) + color [ c ] * cover;

			under [ 3 ] = under [ 3 ] * ( 1.0f - cover ) + cover;

		}

	}

}

bool graphics::sketching_settle ( const stock::list < float >& from, int32_t side, image::picture& out ) {

	const float share = 1.0f / ( SKETCHING_FINER * SKETCHING_FINER );

	if ( !out.create ( side, side, image::layout::RGBA8 ) )
		return false;

	for ( int32_t i = 0; i < side * side; i++ ) {

		float total [ 4 ] = { };

		for ( int32_t s = 0; s < SKETCHING_FINER * SKETCHING_FINER; s++ ) {

			int32_t at = ( ( i / side * SKETCHING_FINER + s / SKETCHING_FINER ) * side * SKETCHING_FINER + i % side * SKETCHING_FINER + s % SKETCHING_FINER ) * 4;

			for ( int32_t k = 0; k < 4; k++ )
				total [ k ] += from [ at + k ] * share;

		}

		for ( int32_t k = 0; k < 3; k++ )
			out.pixels [ i * 4 + k ] = image::unit_to_8 ( total [ 3 ] > 0.0f ? stock::min ( total [ k ] / total [ 3 ], 1.0f ) : 0.0f );

		out.pixels [ i * 4 + 3 ] = image::unit_to_8 ( total [ 3 ] );

	}

	return true;

}
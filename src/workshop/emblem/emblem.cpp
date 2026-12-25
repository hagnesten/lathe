#include "workshop/emblem/emblem.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"

void workshop::emblem_pixels ( int32_t size, stock::list < uint32_t >& out ) {

	const float tile [ 3 ] = { 0.043f, 0.047f, 0.055f };
	const float mark [ 3 ] = { 1.0f, 1.0f, 1.0f };
	float unit = EMBLEM_UNITS / static_cast < float > ( size );

	out.clear ( );

	for ( int32_t y = 0; y < size; y++ ) {

		for ( int32_t x = 0; x < size; x++ ) {

			float body = 0.0f;
			float inked = 0.0f;

			for ( int32_t sy = 0; sy < EMBLEM_SAMPLES; sy++ ) {

				for ( int32_t sx = 0; sx < EMBLEM_SAMPLES; sx++ ) {

					float px = ( static_cast < float > ( x ) + ( static_cast < float > ( sx ) + 0.5f ) / EMBLEM_SAMPLES ) * unit;
					float py = ( static_cast < float > ( y ) + ( static_cast < float > ( sy ) + 0.5f ) / EMBLEM_SAMPLES ) * unit;

					if ( !emblem_inside_rounded ( px, py, 0.0f, 0.0f, EMBLEM_UNITS, EMBLEM_UNITS, EMBLEM_CORNER ) )
						continue;

					body += 1.0f;
					inked += emblem_marked ( px, py ) ? 1.0f : 0.0f;

				}

			}

			float samples = static_cast < float > ( EMBLEM_SAMPLES * EMBLEM_SAMPLES );
			float alpha = body / samples;
			float share = body > 0.0f ? inked / body : 0.0f;
			float color [ 3 ] = { };

			for ( int32_t c = 0; c < 3; c++ )
				color [ c ] = tile [ c ] + ( mark [ c ] - tile [ c ] ) * share;

			out.push ( emblem_pack ( color, alpha ) );

		}

	}

}

bool workshop::emblem_marked ( float x, float y ) {

	float dx = ( x - EMBLEM_MIDDLE ) / EMBLEM_REACH;
	float dy = ( y - EMBLEM_MIDDLE ) / EMBLEM_REACH;
	float away = stock::sqrt ( dx * dx + dy * dy );

	if ( away < EMBLEM_HOLE )
		return emblem_letter ( EMBLEM_MIDDLE + dx, EMBLEM_MIDDLE + dy );

	if ( away <= EMBLEM_ROOT )
		return true;

	if ( away > EMBLEM_TIP )
		return false;

	float turn = stock::atan2 ( dy, dx ) / EMBLEM_TOOTH_STEP;
	float beside = stock::abs ( turn - stock::round ( turn ) ) * EMBLEM_TOOTH_STEP * away;

	return beside <= stock::lerp ( EMBLEM_ROOT_HALF, EMBLEM_TIP_HALF, ( away - EMBLEM_ROOT ) / ( EMBLEM_TIP - EMBLEM_ROOT ) );

}

bool workshop::emblem_letter ( float x, float y ) {

	return emblem_inside_rounded ( x, y, 47.5f, 41.5f, 15.0f, 45.0f, 1.5f ) || emblem_inside_rounded ( x, y, 47.5f, 71.5f, 33.0f, 15.0f, 1.5f );

}

bool workshop::emblem_inside_rounded ( float x, float y, float left, float top, float width, float height, float radius ) {

	if ( x < left || y < top || x > left + width || y > top + height )
		return false;

	float cx = stock::clamp ( x, left + radius, left + width - radius );
	float cy = stock::clamp ( y, top + radius, top + height - radius );
	float dx = x - cx;
	float dy = y - cy;

	return dx * dx + dy * dy <= radius * radius;

}

uint32_t workshop::emblem_pack ( const float* color, float alpha ) {

	uint32_t channels [ 4 ] = { };
	const float values [ 4 ] = { color [ 0 ], color [ 1 ], color [ 2 ], alpha };

	for ( int32_t i = 0; i < 4; i++ )
		channels [ i ] = static_cast < uint32_t > ( stock::clamp ( values [ i ], 0.0f, 1.0f ) * 255.0f + 0.5f );

	return ( channels [ 3 ] << 24 ) | ( channels [ 0 ] << 16 ) | ( channels [ 1 ] << 8 ) | channels [ 2 ];

}
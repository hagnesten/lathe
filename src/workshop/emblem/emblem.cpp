#include "workshop/emblem/emblem.h"
#include "stock/math/scalar/scalar.h"

void workshop::emblem_pixels ( int32_t size, stock::list < uint32_t >& out ) {

	const float accent [ 3 ] = { 0.231f, 0.502f, 0.957f };
	const float mark [ 3 ] = { 1.0f, 1.0f, 1.0f };
	float unit = 20.0f / static_cast < float > ( size );

	out.clear ( );

	for ( int32_t y = 0; y < size; y++ ) {

		for ( int32_t x = 0; x < size; x++ ) {

			float body = 0.0f;
			float inked = 0.0f;

			for ( int32_t sy = 0; sy < EMBLEM_SAMPLES; sy++ ) {

				for ( int32_t sx = 0; sx < EMBLEM_SAMPLES; sx++ ) {

					float px = ( static_cast < float > ( x ) + ( static_cast < float > ( sx ) + 0.5f ) / EMBLEM_SAMPLES ) * unit;
					float py = ( static_cast < float > ( y ) + ( static_cast < float > ( sy ) + 0.5f ) / EMBLEM_SAMPLES ) * unit;

					if ( !emblem_inside_rounded ( px, py, 0.0f, 0.0f, 20.0f, 20.0f, 5.0f ) )
						continue;

					body += 1.0f;
					inked += emblem_cover ( px, py );

				}

			}

			float samples = static_cast < float > ( EMBLEM_SAMPLES * EMBLEM_SAMPLES );
			float alpha = body / samples;
			float share = body > 0.0f ? inked / body : 0.0f;
			float color [ 3 ] = { };

			for ( int32_t c = 0; c < 3; c++ )
				color [ c ] = accent [ c ] + ( mark [ c ] - accent [ c ] ) * share;

			out.push ( emblem_pack ( color, alpha ) );

		}

	}

}

float workshop::emblem_cover ( float x, float y ) {

	float dx = x - 13.0f;
	float dy = y - 6.5f;

	if ( emblem_inside_rounded ( x, y, 5.5f, 4.5f, 3.0f, 11.0f, 1.5f ) || emblem_inside_rounded ( x, y, 5.5f, 12.5f, 9.5f, 3.0f, 1.5f ) || dx * dx + dy * dy <= 4.0f )
		return 1.0f;

	return 0.0f;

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
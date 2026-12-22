#include "video/planes/planes.h"
#include "jobs/loops/loops.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void video::plane::create ( int32_t wide, int32_t high ) {

	width = wide;
	height = high;
	stride = wide + PLANES_BORDER * 2;
	pixels.fill ( stride * ( high + PLANES_BORDER * 2 ), 0 );

}

uint8_t* video::plane::place ( int32_t x, int32_t y ) {

	return pixels.data ( ) + ( y + PLANES_BORDER ) * stride + x + PLANES_BORDER;

}

const uint8_t* video::plane::place ( int32_t x, int32_t y ) const {

	return pixels.data ( ) + ( y + PLANES_BORDER ) * stride + x + PLANES_BORDER;

}

void video::planes_colors ( const uint8_t* rgba, int32_t width, int32_t height, jobs::pool& on, plane* out ) {

	jobs::parallel_for ( on, out [ 1 ].height, PLANES_GRAIN, [ & ] ( const jobs::piece& part ) {

		for ( int64_t row = part.begin; row < part.end; row++ )
			planes_colors_row ( rgba, width, height, static_cast < int32_t > ( row ), out );

	} );

}

void video::planes_colors_row ( const uint8_t* rgba, int32_t width, int32_t height, int32_t row, plane* out ) {

	const uint8_t* from [ 2 ];
	uint8_t* light [ 2 ];

	for ( int32_t i = 0; i < 2; i++ ) {

		from [ i ] = rgba + static_cast < int64_t > ( stock::min ( row * 2 + i, height - 1 ) ) * width * 4;
		light [ i ] = out [ 0 ].place ( 0, row * 2 + i );

	}

	uint8_t* blue = out [ 1 ].place ( 0, row );
	uint8_t* red = out [ 2 ].place ( 0, row );

	for ( int32_t x = 0; x < out [ 1 ].width; x++ ) {

		int32_t sums [ 3 ] = { };

		for ( int32_t i = 0; i < 4; i++ ) {

			int32_t at = x * 2 + i % 2;
			const uint8_t* pixel = from [ i / 2 ] + stock::min ( at, width - 1 ) * 4;

			light [ i / 2 ] [ at ] = static_cast < uint8_t > ( ( pixel [ 0 ] * 16829 + pixel [ 1 ] * 33039 + pixel [ 2 ] * 6416 + 1081344 ) >> 16 );
			sums [ 0 ] += pixel [ 0 ];
			sums [ 1 ] += pixel [ 1 ];
			sums [ 2 ] += pixel [ 2 ];

		}

		blue [ x ] = static_cast < uint8_t > ( ( sums [ 2 ] * 28784 - sums [ 0 ] * 9714 - sums [ 1 ] * 19070 + 33685504 ) >> 18 );
		red [ x ] = static_cast < uint8_t > ( ( sums [ 0 ] * 28784 - sums [ 1 ] * 24103 - sums [ 2 ] * 4681 + 33685504 ) >> 18 );

	}

}

void video::planes_keep ( const image::webp_plane& from, jobs::pool& on, plane& out ) {

	jobs::parallel_for ( on, out.height, PLANES_GRAIN, [ & ] ( const jobs::piece& part ) {

		for ( int32_t y = static_cast < int32_t > ( part.begin ); y < part.end; y++ ) {

			const uint8_t* row = from.place ( 0, y );

			stock::bytes_copy ( out.place ( 0, y ), row, out.width );
			stock::bytes_fill ( out.place ( -PLANES_BORDER, y ), row [ 0 ], PLANES_BORDER );
			stock::bytes_fill ( out.place ( out.width, y ), row [ out.width - 1 ], PLANES_BORDER );

		}

	} );

	for ( int32_t i = 1; i <= PLANES_BORDER; i++ ) {

		stock::bytes_copy ( out.place ( -PLANES_BORDER, -i ), out.place ( -PLANES_BORDER, 0 ), out.stride );
		stock::bytes_copy ( out.place ( -PLANES_BORDER, out.height - 1 + i ), out.place ( -PLANES_BORDER, out.height - 1 ), out.stride );

	}

}
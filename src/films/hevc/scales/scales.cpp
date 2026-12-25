#include "films/hevc/scales/scales.h"
#include "films/hevc/tables/orders/orders.h"
#include "films/hevc/tables/weights/weights.h"
#include "stock/memory/bytes/bytes.h"

void films::hevc_scale_usual ( hevc_scales& to, int32_t size, int32_t matrix ) {

	uint8_t* out = to.lists [ size ] [ matrix ];

	if ( size == 0 )
		stock::bytes_fill ( out, HEVC_FLAT_SCALE, 64 );
	else
		stock::bytes_copy ( out, matrix < 3 ? hevc_weights_inside : hevc_weights_moved, 64 );

	if ( size > 1 )
		to.firsts [ size - 2 ] [ matrix ] = HEVC_FLAT_SCALE;

}

void films::hevc_scales_usual ( hevc_scales& to ) {

	for ( int32_t size = 0; size < 4; size++ )
		for ( int32_t matrix = 0; matrix < 6; matrix++ )
			hevc_scale_usual ( to, size, matrix );

}

bool films::hevc_scale_read ( hevc_scales& to, int32_t size, int32_t matrix, avc_bits& from ) {

	uint8_t* out = to.lists [ size ] [ matrix ];

	if ( !avc_flag ( from ) ) {

		int32_t back = avc_number ( from );
		int32_t step = size == 3 ? 3 : 1;

		if ( from.over || back > matrix / step )
			return false;

		if ( back == 0 ) {

			hevc_scale_usual ( to, size, matrix );
			return true;

		}

		int32_t source = matrix - back * step;

		stock::bytes_copy ( out, to.lists [ size ] [ source ], 64 );

		if ( size > 1 )
			to.firsts [ size - 2 ] [ matrix ] = to.firsts [ size - 2 ] [ source ];

		return true;

	}

	int32_t count = size == 0 ? 16 : 64;
	int32_t next = 8;

	if ( size > 1 ) {

		next = ( avc_signed ( from ) + 8 ) & 255;
		to.firsts [ size - 2 ] [ matrix ] = static_cast < uint8_t > ( next );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		next = ( next + ( avc_signed ( from ) & 255 ) ) & 255;
		out [ i ] = static_cast < uint8_t > ( next );

	}

	return !from.over;

}

bool films::hevc_scales_read ( hevc_scales& to, avc_bits& from ) {

	for ( int32_t size = 0; size < 4; size++ )
		for ( int32_t matrix = 0; matrix < 6; matrix += size == 3 ? 3 : 1 )
			if ( !hevc_scale_read ( to, size, matrix, from ) )
				return false;

	for ( int32_t matrix = 0; matrix < 6; matrix++ ) {

		if ( matrix % 3 == 0 )
			continue;

		stock::bytes_copy ( to.lists [ 3 ] [ matrix ], to.lists [ 2 ] [ matrix ], 64 );
		to.firsts [ 1 ] [ matrix ] = to.firsts [ 0 ] [ matrix ];

	}

	return true;

}

const uint8_t* films::hevc_weights_at ( const hevc_decoder& of, int32_t matrix, int32_t size ) {

	return of.weights [ matrix ] + ( ( 1 << ( size * 2 ) ) - 16 ) / 3;

}

void films::hevc_weights_make ( hevc_decoder& of ) {

	const hevc_scales& from = of.look.scaled ? of.look.scales : of.now.scales;

	if ( !of.now.scaled )
		return;

	for ( int32_t matrix = 0; matrix < 6; matrix++ ) {

		for ( int32_t size = 2; size < 6; size++ ) {

			uint8_t* out = of.weights [ matrix ] + ( ( 1 << ( size * 2 ) ) - 16 ) / 3;
			const uint8_t* list = from.lists [ size - 2 ] [ matrix ];
			int32_t shift = size > 3 ? size - 3 : 0;
			int32_t base = size == 2 ? 2 : 3;
			const uint8_t* order = size == 2 ? hevc_order_4 [ 0 ] : hevc_order_8;
			uint8_t spread [ 64 ];

			for ( int32_t i = 0; i < 1 << ( base * 2 ); i++ )
				spread [ ( ( order [ i ] >> 4 ) << base ) | ( order [ i ] & 15 ) ] = list [ i ];

			for ( int32_t y = 0; y < 1 << size; y++ )
				for ( int32_t x = 0; x < 1 << size; x++ )
					out [ ( y << size ) + x ] = spread [ ( ( y >> shift ) << base ) + ( x >> shift ) ];

			if ( size > 3 )
				out [ 0 ] = from.firsts [ size - 4 ] [ matrix ];

		}

	}

}
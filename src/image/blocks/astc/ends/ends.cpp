#include "image/blocks/astc/ends/ends.h"
#include "stock/essentials/basics/basics.h"

void image::astc_shift_sign ( int32_t& moved, int32_t& base ) {

	base = ( base >> 1 ) | ( moved & 0x80 );
	moved = ( ( ( moved >> 1 ) & 0x3f ) ^ 0x20 ) - 0x20;

}

void image::astc_pair ( astc_ends& out, const int32_t a [ 4 ], const int32_t b [ 4 ], bool contract ) {

	const int32_t* from [ 2 ] = { contract ? b : a, contract ? a : b };

	for ( int32_t e = 0; e < 2; e++ )
		for ( int32_t c = 0; c < 4; c++ )
			out.colors [ e ] [ c ] = stock::clamp ( contract && c < 2 ? ( from [ e ] [ c ] + from [ e ] [ 2 ] ) >> 1 : from [ e ] [ c ], 0, 255 );

}

void image::astc_ends_scaled ( const uint8_t* in, astc_ends& out ) {

	constexpr uint8_t shifts [ 6 ] = { 1, 1, 2, 3, 4, 5 };

	int32_t code = ( in [ 0 ] >> 6 ) | ( ( in [ 1 ] >> 5 ) & 4 ) | ( ( in [ 2 ] >> 4 ) & 8 );
	int32_t major = 0;
	int32_t mode = 5;

	if ( ( code & 12 ) != 12 ) {

		major = code >> 2;
		mode = code & 3;

	} else if ( code != 15 ) {

		major = code & 3;
		mode = 4;

	}

	int32_t red = in [ 0 ] & 0x3f;
	int32_t green = in [ 1 ] & 0x1f;
	int32_t blue = in [ 2 ] & 0x1f;
	int32_t scale = in [ 3 ] & 0x1f;
	int32_t x0 = ( in [ 1 ] >> 6 ) & 1;
	int32_t x1 = ( in [ 1 ] >> 5 ) & 1;
	int32_t x2 = ( in [ 2 ] >> 6 ) & 1;
	int32_t x3 = ( in [ 2 ] >> 5 ) & 1;
	int32_t x4 = in [ 3 ] >> 7;
	int32_t x5 = ( in [ 3 ] >> 6 ) & 1;
	int32_t x6 = ( in [ 3 ] >> 5 ) & 1;
	int32_t is = 1 << mode;

	green |= ( is & 0x30 ? x0 << 6 : 0 ) | ( is & 0x3a ? x1 << 5 : 0 );
	blue |= ( is & 0x30 ? x2 << 6 : 0 ) | ( is & 0x3a ? x3 << 5 : 0 );
	scale |= ( is & 0x3d ? x6 << 5 : 0 ) | ( is & 0x2d ? x5 << 6 : 0 ) | ( is & 0x04 ? x4 << 7 : 0 );
	red |= ( is & 0x3b ? x4 << 6 : 0 ) | ( is & 0x04 ? x3 << 6 : 0 ) | ( is & 0x10 ? x5 << 7 : 0 ) | ( is & 0x0f ? x2 << 7 : 0 );
	red |= ( is & 0x05 ? x1 << 8 : 0 ) | ( is & 0x0a ? x0 << 8 : 0 ) | ( is & 0x05 ? x0 << 9 : 0 ) | ( is & 0x02 ? x6 << 9 : 0 );
	red |= ( is & 0x01 ? x3 << 10 : 0 ) | ( is & 0x02 ? x5 << 10 : 0 );

	int32_t shift = shifts [ mode ];
	int32_t color [ 3 ] = { red << shift, green << shift, blue << shift };

	if ( mode != 5 ) {

		color [ 1 ] = color [ 0 ] - color [ 1 ];
		color [ 2 ] = color [ 0 ] - color [ 2 ];

	}

	stock::swap ( color [ 0 ], color [ major ] );

	for ( int32_t c = 0; c < 3; c++ ) {

		out.colors [ 0 ] [ c ] = stock::clamp ( color [ c ] - ( scale << shift ), 0, 0xfff );
		out.colors [ 1 ] [ c ] = stock::clamp ( color [ c ], 0, 0xfff );

	}

}

void image::astc_ends_wide ( const uint8_t* in, astc_ends& out ) {

	constexpr uint8_t signs [ 8 ] = { 7, 6, 7, 6, 5, 6, 5, 6 };

	int32_t major = ( in [ 4 ] >> 7 ) | ( ( in [ 5 ] >> 6 ) & 2 );

	if ( major == 3 ) {

		for ( int32_t e = 0; e < 2; e++ ) {

			out.colors [ e ] [ 0 ] = in [ e ] << 4;
			out.colors [ e ] [ 1 ] = in [ 2 + e ] << 4;
			out.colors [ e ] [ 2 ] = ( in [ 4 + e ] & 0x7f ) << 5;

		}

		return;

	}

	int32_t mode = ( in [ 1 ] >> 7 ) | ( ( in [ 2 ] >> 6 ) & 2 ) | ( ( in [ 3 ] >> 5 ) & 4 );
	int32_t a = in [ 0 ] | ( ( in [ 1 ] & 0x40 ) << 2 );
	int32_t b0 = in [ 2 ] & 0x3f;
	int32_t b1 = in [ 3 ] & 0x3f;
	int32_t c = in [ 1 ] & 0x3f;
	int32_t top = 1 << ( signs [ mode ] - 1 );
	int32_t d0 = ( ( in [ 4 ] & ( top * 2 - 1 ) ) ^ top ) - top;
	int32_t d1 = ( ( in [ 5 ] & ( top * 2 - 1 ) ) ^ top ) - top;
	int32_t x0 = ( in [ 2 ] >> 6 ) & 1;
	int32_t x1 = ( in [ 3 ] >> 6 ) & 1;
	int32_t x2 = ( in [ 4 ] >> 6 ) & 1;
	int32_t x3 = ( in [ 5 ] >> 6 ) & 1;
	int32_t x4 = ( in [ 4 ] >> 5 ) & 1;
	int32_t x5 = ( in [ 5 ] >> 5 ) & 1;
	int32_t is = 1 << mode;

	a |= ( is & 0xa4 ? x0 << 9 : 0 ) | ( is & 0x08 ? x2 << 9 : 0 ) | ( is & 0x50 ? x4 << 9 : 0 );
	a |= ( is & 0x50 ? x5 << 10 : 0 ) | ( is & 0xa0 ? x1 << 10 : 0 ) | ( is & 0xc0 ? x2 << 11 : 0 );
	c |= ( is & 0x04 ? x1 << 6 : 0 ) | ( is & 0xe8 ? x3 << 6 : 0 ) | ( is & 0x20 ? x2 << 7 : 0 );
	b0 |= ( is & 0x5b ? x0 << 6 : 0 ) | ( is & 0x12 ? x2 << 7 : 0 );
	b1 |= ( is & 0x5b ? x1 << 6 : 0 ) | ( is & 0x12 ? x3 << 7 : 0 );

	int32_t scale = 1 << ( ( mode >> 1 ) ^ 3 );
	int32_t colors [ 2 ] [ 3 ] = { { a - c, a - b0 - c - d0, a - b1 - c - d1 }, { a, a - b0, a - b1 } };

	for ( int32_t e = 0; e < 2; e++ ) {

		stock::swap ( colors [ e ] [ 0 ], colors [ e ] [ major ] );

		for ( int32_t i = 0; i < 3; i++ )
			out.colors [ e ] [ i ] = stock::clamp ( colors [ e ] [ i ] * scale, 0, 0xfff );

	}

}

void image::astc_ends_wide_alpha ( const uint8_t* in, astc_ends& out ) {

	int32_t mode = ( in [ 0 ] >> 7 ) | ( ( in [ 1 ] >> 6 ) & 2 );
	int32_t base = in [ 0 ] & 0x7f;
	int32_t moved = in [ 1 ] & 0x7f;

	if ( mode == 3 ) {

		out.colors [ 0 ] [ 3 ] = base << 5;
		out.colors [ 1 ] [ 3 ] = moved << 5;

		return;

	}

	base |= ( moved << ( mode + 1 ) ) & 0x780;
	moved = ( ( moved & ( 0x3f >> mode ) ) ^ ( 0x20 >> mode ) ) - ( 0x20 >> mode );
	out.colors [ 0 ] [ 3 ] = base << ( 4 - mode );
	out.colors [ 1 ] [ 3 ] = stock::clamp ( ( base + moved ) * ( 1 << ( 4 - mode ) ), 0, 0xfff );

}

void image::astc_ends_read ( int32_t mode, const uint8_t* in, astc_ends& out ) {

	int32_t v [ 8 ];

	for ( int32_t i = 0; i < 8; i++ )
		v [ i ] = i < ( ( mode >> 2 ) + 1 ) * 2 ? in [ i ] : 255;

	out.wide_color = mode == 2 || mode == 3 || mode == 7 || mode == 11 || mode >= 14;
	out.wide_alpha = out.wide_color && mode != 14;
	out.colors [ 0 ] [ 3 ] = out.colors [ 1 ] [ 3 ] = out.wide_alpha ? 0x780 : 255;

	if ( mode == 0 || mode == 4 ) {

		const int32_t a [ 4 ] = { v [ 0 ], v [ 0 ], v [ 0 ], v [ 2 ] };
		const int32_t b [ 4 ] = { v [ 1 ], v [ 1 ], v [ 1 ], v [ 3 ] };

		astc_pair ( out, a, b, false );

	} else if ( mode == 1 ) {

		int32_t low = ( v [ 0 ] >> 2 ) | ( v [ 1 ] & 0xc0 );
		int32_t high = low + ( v [ 1 ] & 0x3f );
		const int32_t a [ 4 ] = { low, low, low, 255 };
		const int32_t b [ 4 ] = { high, high, high, 255 };

		astc_pair ( out, a, b, false );

	} else if ( mode == 2 || mode == 3 ) {

		int32_t low;
		int32_t high;

		if ( mode == 2 ) {

			bool rising = v [ 1 ] >= v [ 0 ];

			low = rising ? v [ 0 ] << 4 : ( v [ 1 ] << 4 ) + 8;
			high = rising ? v [ 1 ] << 4 : ( v [ 0 ] << 4 ) - 8;

		} else {

			bool coarse = ( v [ 0 ] & 0x80 ) != 0;

			low = coarse ? ( ( v [ 1 ] & 0xe0 ) << 4 ) | ( ( v [ 0 ] & 0x7f ) << 2 ) : ( ( v [ 1 ] & 0xf0 ) << 4 ) | ( ( v [ 0 ] & 0x7f ) << 1 );
			high = stock::min ( low + ( coarse ? ( v [ 1 ] & 0x1f ) << 2 : ( v [ 1 ] & 0xf ) << 1 ), 0xfff );

		}

		for ( int32_t c = 0; c < 3; c++ ) {

			out.colors [ 0 ] [ c ] = low;
			out.colors [ 1 ] [ c ] = high;

		}

	} else if ( mode == 6 || mode == 10 ) {

		const int32_t a [ 4 ] = { ( v [ 0 ] * v [ 3 ] ) >> 8, ( v [ 1 ] * v [ 3 ] ) >> 8, ( v [ 2 ] * v [ 3 ] ) >> 8, v [ 4 ] };
		const int32_t b [ 4 ] = { v [ 0 ], v [ 1 ], v [ 2 ], v [ 5 ] };

		astc_pair ( out, a, b, false );

	} else if ( mode == 7 ) {

		astc_ends_scaled ( in, out );

	} else if ( mode == 8 || mode == 12 ) {

		const int32_t a [ 4 ] = { v [ 0 ], v [ 2 ], v [ 4 ], v [ 6 ] };
		const int32_t b [ 4 ] = { v [ 1 ], v [ 3 ], v [ 5 ], v [ 7 ] };

		astc_pair ( out, a, b, b [ 0 ] + b [ 1 ] + b [ 2 ] < a [ 0 ] + a [ 1 ] + a [ 2 ] );

	} else if ( mode == 5 || mode == 9 || mode == 13 ) {

		int32_t given = mode == 5 ? 4 : mode == 9 ? 6 : 8;

		for ( int32_t i = 0; i < given; i += 2 )
			astc_shift_sign ( v [ i + 1 ], v [ i ] );

		if ( mode == 9 )
			v [ 7 ] = 0;

		int32_t alpha = mode == 5 ? 2 : 6;
		int32_t green = mode == 5 ? 0 : 2;
		int32_t blue = mode == 5 ? 0 : 4;
		const int32_t a [ 4 ] = { v [ 0 ], v [ green ], v [ blue ], v [ alpha ] };
		const int32_t b [ 4 ] = { v [ 0 ] + v [ 1 ], v [ green ] + v [ green + 1 ], v [ blue ] + v [ blue + 1 ], v [ alpha ] + v [ alpha + 1 ] };

		astc_pair ( out, a, b, mode != 5 && v [ 1 ] + v [ 3 ] + v [ 5 ] < 0 );

	} else {

		astc_ends_wide ( in, out );

		if ( mode == 14 ) {

			out.colors [ 0 ] [ 3 ] = v [ 6 ];
			out.colors [ 1 ] [ 3 ] = v [ 7 ];

		} else if ( mode == 15 ) {

			astc_ends_wide_alpha ( in + 6, out );

		}

	}

}
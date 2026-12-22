#include "image/blocks/halves/halves.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

constinit const int32_t image::halves_steps [ 8 ] [ 2 ] = { { 2, 8 }, { 5, 17 }, { 9, 29 }, { 13, 42 }, { 18, 60 }, { 24, 80 }, { 33, 106 }, { 47, 183 } };

constinit const int32_t image::halves_gaps [ 8 ] = { 3, 6, 11, 16, 23, 32, 41, 64 };

constinit const int32_t image::halves_alphas [ 16 ] [ 8 ] = {
	{ -3, -6, -9, -15, 2, 5, 8, 14 },
	{ -3, -7, -10, -13, 2, 6, 9, 12 },
	{ -2, -5, -8, -13, 1, 4, 7, 12 },
	{ -2, -4, -6, -13, 1, 3, 5, 12 },
	{ -3, -6, -8, -12, 2, 5, 7, 11 },
	{ -3, -7, -9, -11, 2, 6, 8, 10 },
	{ -4, -7, -8, -11, 3, 6, 7, 10 },
	{ -3, -5, -8, -11, 2, 4, 7, 10 },
	{ -2, -6, -8, -10, 1, 5, 7, 9 },
	{ -2, -5, -8, -10, 1, 4, 7, 9 },
	{ -2, -4, -8, -10, 1, 3, 7, 9 },
	{ -2, -5, -7, -10, 1, 4, 6, 9 },
	{ -3, -4, -7, -10, 2, 3, 6, 9 },
	{ -1, -2, -3, -10, 0, 1, 2, 9 },
	{ -4, -6, -8, -9, 3, 5, 7, 8 },
	{ -3, -5, -7, -9, 2, 4, 6, 8 }
};

uint32_t image::halves_mask ( bool stacked, int32_t half ) {

	uint32_t first = stacked ? 0x00ffu : 0x3333u;

	return half == 0 ? first : first ^ 0xffffu;

}

int32_t image::halves_paint ( const uint8_t* rgba, uint32_t mask, const int32_t paint [ 4 ] [ 3 ], uint32_t& picks ) {

	int32_t error = 0;

	picks = 0;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		if ( ( mask >> i & 1u ) == 0 )
			continue;

		int32_t best = HALVES_WORST;
		uint32_t pick = 0;

		for ( int32_t k = 0; k < 4; k++ ) {

			int32_t away = 0;

			for ( int32_t c = 0; c < 3; c++ ) {

				int32_t apart = rgba [ i * 4 + c ] - stock::clamp ( paint [ k ] [ c ], 0, 255 );

				away += apart * apart;

			}

			if ( away < best ) {

				best = away;
				pick = static_cast < uint32_t > ( k );

			}

		}

		int32_t place = i % 4 * 4 + i / 4;

		picks |= ( pick & 1u ) << place | ( pick >> 1 ) << ( place + 16 );
		error += best;

	}

	return error;

}

void image::halves_middle ( const uint8_t* rgba, uint32_t mask, float* out ) {

	float count = 0.0f;

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = 0.0f;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		if ( ( mask >> i & 1u ) == 0 )
			continue;

		count += 1.0f;

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] += rgba [ i * 4 + c ];

	}

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] /= stock::max ( count, 1.0f );

}

void image::halves_try ( const uint8_t* rgba, uint32_t mask, int32_t most, const int32_t* color, half_fit& best ) {

	for ( int32_t table = 0; table < 8; table++ ) {

		int32_t paint [ 4 ] [ 3 ];
		uint32_t picks = 0;

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t shown = most == 15 ? color [ c ] * 17 : color [ c ] << 3 | color [ c ] >> 2;

			for ( int32_t k = 0; k < 4; k++ )
				paint [ k ] [ c ] = shown + ( k < 2 ? halves_steps [ table ] [ k ] : -halves_steps [ table ] [ k - 2 ] );

		}

		int32_t error = halves_paint ( rgba, mask, paint, picks );

		if ( error >= best.error )
			continue;

		best.error = error;
		best.table = table;
		best.picks = picks;

		for ( int32_t c = 0; c < 3; c++ )
			best.color [ c ] = color [ c ];

	}

}

void image::halves_find ( const uint8_t* rgba, uint32_t mask, int32_t most, effort care, const int32_t* low, const int32_t* high, half_fit& best ) {

	float middle [ 3 ];
	int32_t color [ 3 ];
	bool better = true;
	int32_t turns = care == effort::QUICK ? 0 : care == effort::GOOD ? 2 : 8;

	halves_middle ( rgba, mask, middle );

	for ( int32_t c = 0; c < 3; c++ )
		color [ c ] = stock::clamp ( static_cast < int32_t > ( middle [ c ] * static_cast < float > ( most ) / 255.0f + 0.5f ), low [ c ], high [ c ] );

	halves_try ( rgba, mask, most, color, best );

	for ( int32_t turn = 0; better && turn < turns && best.error > 0; turn++ ) {

		int32_t before = best.error;

		for ( int32_t k = 0; k < 6; k++ ) {

			for ( int32_t c = 0; c < 3; c++ )
				color [ c ] = best.color [ c ];

			color [ k / 2 ] += k % 2 == 0 ? -1 : 1;

			if ( color [ k / 2 ] >= low [ k / 2 ] && color [ k / 2 ] <= high [ k / 2 ] )
				halves_try ( rgba, mask, most, color, best );

		}

		better = best.error < before;

	}

}

void image::halves_split ( const uint8_t* rgba, bool stacked, bool close, effort care, half_block& best ) {

	half_fit halves [ 2 ];
	int32_t most = close ? 31 : 15;
	int32_t low [ 3 ] = { };
	int32_t high [ 3 ] = { most, most, most };

	halves_find ( rgba, halves_mask ( stacked, 0 ), most, care, low, high, halves [ 0 ] );

	for ( int32_t c = 0; close && c < 3; c++ ) {

		low [ c ] = stock::max ( halves [ 0 ].color [ c ] - 4, 0 );
		high [ c ] = stock::min ( halves [ 0 ].color [ c ] + 3, 31 );

	}

	halves_find ( rgba, halves_mask ( stacked, 1 ), most, care, low, high, halves [ 1 ] );

	int32_t error = halves [ 0 ].error + halves [ 1 ].error;

	if ( error >= best.error )
		return;

	best.error = error;
	best.bits = static_cast < uint64_t > ( halves [ 0 ].table << 5 | halves [ 1 ].table << 2 | ( close ? 2 : 0 ) | ( stacked ? 1 : 0 ) ) << 32 | halves [ 0 ].picks | halves [ 1 ].picks;

	for ( int32_t c = 0; c < 3; c++ ) {

		int32_t pair = close ? halves [ 0 ].color [ c ] << 3 | ( ( halves [ 1 ].color [ c ] - halves [ 0 ].color [ c ] ) & 7 ) : halves [ 0 ].color [ c ] << 4 | halves [ 1 ].color [ c ];

		best.bits |= static_cast < uint64_t > ( pair ) << ( 56 - c * 8 );

	}

}

uint64_t image::halves_spill ( int32_t high, int32_t low, int32_t at ) {

	int32_t whole = high << 3 | low | ( high + low >= 4 ? 0xe0 : 0x04 );

	return static_cast < uint64_t > ( whole ) << at;

}

void image::halves_tones ( const int32_t colors [ 2 ] [ 3 ], bool even, int32_t gap, int32_t paint [ 4 ] [ 3 ] ) {

	int32_t apart = halves_gaps [ gap ];

	for ( int32_t c = 0; c < 3; c++ ) {

		int32_t first = colors [ 0 ] [ c ] * 17;
		int32_t second = colors [ 1 ] [ c ] * 17;

		paint [ 0 ] [ c ] = even ? first + apart : first;
		paint [ 1 ] [ c ] = even ? first - apart : second + apart;
		paint [ 2 ] [ c ] = even ? second + apart : second;
		paint [ 3 ] [ c ] = second - apart;

	}

}

uint64_t image::halves_tones_bits ( const int32_t colors [ 2 ] [ 3 ], bool even, int32_t gap ) {

	const int32_t* a = colors [ 0 ];
	const int32_t* b = colors [ 1 ];

	if ( !even ) {

		uint64_t rest = static_cast < uint64_t > ( a [ 1 ] << 20 | a [ 2 ] << 16 | b [ 0 ] << 12 | b [ 1 ] << 8 | b [ 2 ] << 4 | ( gap >> 1 ) << 2 | 2 | ( gap & 1 ) );

		return halves_spill ( a [ 0 ] >> 2, a [ 0 ] & 3, 56 ) | rest << 32;

	}

	uint64_t green = halves_spill ( ( a [ 1 ] & 1 ) << 1 | a [ 2 ] >> 3, a [ 2 ] >> 1 & 3, 48 );
	int32_t red = ( a [ 1 ] >> 1 & 4 ) << 5 | a [ 0 ] << 3 | a [ 1 ] >> 1;
	int32_t rest = ( a [ 2 ] & 1 ) << 15 | b [ 0 ] << 11 | b [ 1 ] << 7 | b [ 2 ] << 3 | gap >> 2 << 2 | 2 | ( gap >> 1 & 1 );

	return static_cast < uint64_t > ( red ) << 56 | green | static_cast < uint64_t > ( rest ) << 32;

}

void image::halves_two_tones ( const uint8_t* rgba, half_block& best ) {

	block_points points;
	float from [ 4 ];
	float to [ 4 ];
	float sums [ 2 ] [ 4 ] = { };

	points.channels = 3;
	points.count = BLOCK_PIXELS;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ )
		for ( int32_t c = 0; c < 3; c++ )
			points.values [ i ] [ c ] = rgba [ i * 4 + c ];

	fitting_line ( points, from, to );

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		float along = 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			along += ( points.values [ i ] [ c ] - ( from [ c ] + to [ c ] ) * 0.5f ) * ( to [ c ] - from [ c ] );

		float* sum = sums [ along > 0.0f ? 1 : 0 ];

		sum [ 3 ] += 1.0f;

		for ( int32_t c = 0; c < 3; c++ )
			sum [ c ] += points.values [ i ] [ c ];

	}

	if ( sums [ 1 ] [ 3 ] <= 0.0f )
		return;

	for ( int32_t k = 0; k < 32; k++ ) {

		int32_t colors [ 2 ] [ 3 ];
		int32_t paint [ 4 ] [ 3 ];
		bool even = k >= 16;
		int32_t gap = k % 8;
		int32_t turned = k / 8 % 2;
		uint32_t picks = 0;

		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t e = 0; e < 2; e++ )
				colors [ e ] [ c ] = stock::clamp ( static_cast < int32_t > ( sums [ e ^ turned ] [ c ] / sums [ e ^ turned ] [ 3 ] / 17.0f + 0.5f ), 0, 15 );

		int32_t first = colors [ 0 ] [ 0 ] << 8 | colors [ 0 ] [ 1 ] << 4 | colors [ 0 ] [ 2 ];
		int32_t second = colors [ 1 ] [ 0 ] << 8 | colors [ 1 ] [ 1 ] << 4 | colors [ 1 ] [ 2 ];

		if ( even && ( first >= second ) != ( gap % 2 == 1 ) )
			continue;

		halves_tones ( colors, even, gap, paint );

		int32_t error = halves_paint ( rgba, HALVES_WHOLE, paint, picks );

		if ( error >= best.error )
			continue;

		best.error = error;
		best.bits = halves_tones_bits ( colors, even, gap ) | picks;

	}

}

void image::halves_slope_color ( const int32_t corners [ 3 ] [ 3 ], int32_t x, int32_t y, int32_t* out ) {

	for ( int32_t c = 0; c < 3; c++ ) {

		int32_t shown [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			shown [ k ] = c == 1 ? corners [ k ] [ c ] << 1 | corners [ k ] [ c ] >> 6 : corners [ k ] [ c ] << 2 | corners [ k ] [ c ] >> 4;

		out [ c ] = stock::clamp ( ( x * ( shown [ 1 ] - shown [ 0 ] ) + y * ( shown [ 2 ] - shown [ 0 ] ) + 4 * shown [ 0 ] + 2 ) >> 2, 0, 255 );

	}

}

int32_t image::halves_slope_error ( const uint8_t* rgba, const int32_t corners [ 3 ] [ 3 ] ) {

	int32_t error = 0;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		int32_t color [ 3 ];

		halves_slope_color ( corners, i % 4, i / 4, color );

		for ( int32_t c = 0; c < 3; c++ )
			error += ( rgba [ i * 4 + c ] - color [ c ] ) * ( rgba [ i * 4 + c ] - color [ c ] );

	}

	return error;

}

void image::halves_slope ( const uint8_t* rgba, effort care, half_block& best ) {

	int32_t corners [ 3 ] [ 3 ];
	int32_t turns = care == effort::QUICK ? 0 : care == effort::GOOD ? 1 : 4;

	for ( int32_t c = 0; c < 3; c++ ) {

		float middle = 0.0f;
		float across = 0.0f;
		float down = 0.0f;
		float most = c == 1 ? 127.0f : 63.0f;

		for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

			float value = rgba [ i * 4 + c ];

			middle += value / 16.0f;
			across += value * ( static_cast < float > ( i % 4 ) - 1.5f ) / 20.0f;
			down += value * ( static_cast < float > ( i / 4 ) - 1.5f ) / 20.0f;

		}

		float start = middle - ( across + down ) * 1.5f;
		const float wanted [ 3 ] = { start, start + across * 4.0f, start + down * 4.0f };

		for ( int32_t k = 0; k < 3; k++ )
			corners [ k ] [ c ] = static_cast < int32_t > ( stock::clamp ( wanted [ k ] * most / 255.0f + 0.5f, 0.0f, most ) );

	}

	int32_t error = halves_slope_error ( rgba, corners );
	bool better = true;

	for ( int32_t turn = 0; better && turn < turns && error > 0; turn++ ) {

		better = false;

		for ( int32_t k = 0; k < 18; k++ ) {

			int32_t& corner = corners [ k / 2 % 3 ] [ k / 6 ];
			int32_t kept = corner;

			corner = stock::clamp ( corner + ( k % 2 == 0 ? -1 : 1 ), 0, k / 6 == 1 ? 127 : 63 );

			int32_t tried = halves_slope_error ( rgba, corners );

			if ( tried < error ) {

				error = tried;
				better = true;

			} else {

				corner = kept;

			}

		}

	}

	if ( error >= best.error )
		return;

	const int32_t* start = corners [ 0 ];
	const int32_t* across = corners [ 1 ];
	const int32_t* down = corners [ 2 ];
	int32_t red = ( start [ 0 ] >> 1 & 1 ) << 7 | start [ 0 ] << 1 | start [ 1 ] >> 6;
	int32_t green = ( start [ 1 ] >> 1 & 1 ) << 7 | ( start [ 1 ] & 63 ) << 1 | start [ 2 ] >> 5;
	uint64_t blue = halves_spill ( start [ 2 ] >> 3 & 3, start [ 2 ] >> 1 & 3, 40 );
	uint32_t slopes = static_cast < uint32_t > ( across [ 1 ] ) << 25 | static_cast < uint32_t > ( across [ 2 ] << 19 | down [ 0 ] << 13 | down [ 1 ] << 6 | down [ 2 ] );
	int32_t rest = ( start [ 2 ] & 1 ) << 7 | across [ 0 ] >> 1 << 2 | 2 | ( across [ 0 ] & 1 );

	best.error = error;
	best.bits = static_cast < uint64_t > ( red ) << 56 | static_cast < uint64_t > ( green ) << 48 | blue | static_cast < uint64_t > ( rest ) << 32 | slopes;

}

void image::halves_color_encode ( const uint8_t* rgba, effort care, uint8_t* out ) {

	half_block best;

	for ( int32_t k = 0; k < 4; k++ )
		halves_split ( rgba, k % 2 == 1, k >= 2, care, best );

	halves_slope ( rgba, care, best );

	if ( care != effort::QUICK )
		halves_two_tones ( rgba, best );

	for ( int32_t i = 0; i < 8; i++ )
		out [ i ] = static_cast < uint8_t > ( best.bits >> ( 56 - i * 8 ) );

}

int32_t image::halves_alpha_error ( const uint8_t* values, int32_t stride, int32_t middle, int32_t scale, int32_t table, uint64_t& picks ) {

	int32_t error = 0;

	picks = 0;

	for ( int32_t place = 0; place < BLOCK_PIXELS; place++ ) {

		int32_t value = values [ ( place % 4 * 4 + place / 4 ) * stride ];
		int32_t best = HALVES_WORST;
		uint64_t pick = 0;

		for ( int32_t k = 0; k < 8; k++ ) {

			int32_t apart = value - stock::clamp ( middle + halves_alphas [ table ] [ k ] * scale, 0, 255 );

			if ( apart * apart < best ) {

				best = apart * apart;
				pick = static_cast < uint64_t > ( k );

			}

		}

		picks = picks << 3 | pick;
		error += best;

	}

	return error;

}

void image::halves_alpha_encode ( const uint8_t* values, int32_t stride, uint8_t* out ) {

	int32_t least = 255;
	int32_t most = 0;
	int32_t best = HALVES_WORST;
	uint64_t bits = 0;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		least = stock::min < int32_t > ( least, values [ i * stride ] );
		most = stock::max < int32_t > ( most, values [ i * stride ] );

	}

	for ( int32_t table = 0; table < 16; table++ ) {

		int32_t low = halves_alphas [ table ] [ 3 ];
		int32_t high = halves_alphas [ table ] [ 7 ];
		int32_t near = ( most - least + ( high - low ) / 2 ) / ( high - low );

		for ( int32_t scale = stock::max ( near - 1, 1 ); scale <= stock::min ( near + 1, 15 ) && best > 0; scale++ ) {

			int32_t start = ( least + most - ( low + high ) * scale ) / 2;

			for ( int32_t middle = stock::max ( start - 2, 0 ); middle <= stock::min ( start + 2, 255 ) && best > 0; middle++ ) {

				uint64_t picks = 0;
				int32_t error = halves_alpha_error ( values, stride, middle, scale, table, picks );

				if ( error >= best )
					continue;

				best = error;
				bits = static_cast < uint64_t > ( middle << 8 | scale << 4 | table ) << 48 | picks;

			}

		}

	}

	for ( int32_t i = 0; i < 8; i++ )
		out [ i ] = static_cast < uint8_t > ( bits >> ( 56 - i * 8 ) );

}
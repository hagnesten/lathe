#include "image/blocks/pairs/pairs.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void image::pairs_color_table ( const int32_t ends [ 2 ] [ 3 ], bool four, int32_t table [ 4 ] [ 3 ] ) {

	for ( int32_t c = 0; c < 3; c++ ) {

		int32_t a = c == 1 ? ends [ 0 ] [ c ] << 2 | ends [ 0 ] [ c ] >> 4 : ends [ 0 ] [ c ] << 3 | ends [ 0 ] [ c ] >> 2;
		int32_t b = c == 1 ? ends [ 1 ] [ c ] << 2 | ends [ 1 ] [ c ] >> 4 : ends [ 1 ] [ c ] << 3 | ends [ 1 ] [ c ] >> 2;

		table [ 0 ] [ c ] = a;
		table [ 1 ] [ c ] = b;
		table [ 2 ] [ c ] = four ? ( a * 2 + b + 1 ) / 3 : ( a + b + 1 ) / 2;
		table [ 3 ] [ c ] = four ? ( a + b * 2 + 1 ) / 3 : 0;

	}

}

void image::pairs_color_pick ( const block_points& points, bool four, color_pair& pair ) {

	int32_t table [ 4 ] [ 3 ];

	pairs_color_table ( pair.ends, four, table );
	pair.error = 0.0f;
	pair.picks = 0;

	for ( int32_t i = 0; i < points.count; i++ ) {

		float best = stock::float_infinity;
		uint32_t pick = 0;

		for ( int32_t k = 0; k < ( four ? 4 : 3 ); k++ ) {

			float away = 0.0f;

			for ( int32_t c = 0; c < 3; c++ ) {

				float apart = points.values [ i ] [ c ] - static_cast < float > ( table [ k ] [ c ] );

				away += apart * apart;

			}

			if ( away < best ) {

				best = away;
				pick = static_cast < uint32_t > ( k );

			}

		}

		pair.picks |= pick << ( points.places [ i ] * 2 );
		pair.error += best;

	}

}

void image::pairs_color_ends ( const float* from, const float* to, color_pair& pair ) {

	for ( int32_t c = 0; c < 3; c++ ) {

		int32_t most = c == 1 ? 63 : 31;

		pair.ends [ 0 ] [ c ] = stock::clamp ( static_cast < int32_t > ( from [ c ] * static_cast < float > ( most ) / 255.0f + 0.5f ), 0, most );
		pair.ends [ 1 ] [ c ] = stock::clamp ( static_cast < int32_t > ( to [ c ] * static_cast < float > ( most ) / 255.0f + 0.5f ), 0, most );

	}

}

void image::pairs_color_climb ( const block_points& points, bool four, color_pair& pair ) {

	bool better = true;

	for ( int32_t turn = 0; better && turn < 8 && pair.error > 0.0f; turn++ ) {

		better = false;

		for ( int32_t k = 0; k < 12; k++ ) {

			color_pair trial = pair;
			int32_t& end = trial.ends [ k >> 1 & 1 ] [ k / 4 ];

			end += k & 1 ? 1 : -1;

			if ( end < 0 || end > ( k / 4 == 1 ? 63 : 31 ) )
				continue;

			pairs_color_pick ( points, four, trial );

			if ( trial.error < pair.error ) {

				pair = trial;
				better = true;

			}

		}

	}

}

void image::pairs_color_flat ( const block_points& points, color_pair& pair ) {

	for ( int32_t c = 0; c < 3; c++ ) {

		int32_t wanted = static_cast < int32_t > ( points.values [ 0 ] [ c ] );
		int32_t most = c == 1 ? 63 : 31;
		int32_t near = wanted * most / 255;
		int32_t best = 1 << 20;

		for ( int32_t a = stock::max ( near - 3, 0 ); a <= stock::min ( near + 4, most ); a++ ) {

			for ( int32_t b = stock::max ( near - 3, 0 ); b <= stock::min ( near + 4, most ); b++ ) {

				int32_t ends [ 2 ] [ 3 ] = { };
				int32_t table [ 4 ] [ 3 ];

				ends [ 0 ] [ c ] = a;
				ends [ 1 ] [ c ] = b;
				pairs_color_table ( ends, true, table );

				int32_t away = stock::abs ( table [ 2 ] [ c ] - wanted ) * 256 + stock::abs ( a - b );

				if ( away < best ) {

					best = away;
					pair.ends [ 0 ] [ c ] = a;
					pair.ends [ 1 ] [ c ] = b;

				}

			}

		}

	}

	pairs_color_pick ( points, true, pair );

}

void image::pairs_color_encode ( const uint8_t* rgba, bool cut, uint8_t* out ) {

	block_points points;
	uint32_t clear = 0;
	bool flat = true;

	points.channels = 3;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		if ( cut && rgba [ i * 4 + 3 ] < PAIRS_CLEAR_BELOW ) {

			clear |= 3u << ( i * 2 );

			continue;

		}

		for ( int32_t c = 0; c < 3; c++ ) {

			points.values [ points.count ] [ c ] = rgba [ i * 4 + c ];
			flat = flat && points.values [ points.count ] [ c ] == points.values [ 0 ] [ c ];

		}

		points.places [ points.count++ ] = i;

	}

	bool four = clear == 0;
	color_pair pair;

	if ( points.count > 0 ) {

		float from [ 4 ];
		float to [ 4 ];

		fitting_line ( points, from, to );
		pairs_color_ends ( from, to, pair );
		pairs_color_pick ( points, four, pair );

		for ( int32_t turn = 0; turn < 3; turn++ ) {

			const float shares [ 4 ] = { 0.0f, 1.0f, four ? 1.0f / 3.0f : 0.5f, 2.0f / 3.0f };
			float placed [ BLOCK_PIXELS ];
			color_pair trial;

			for ( int32_t i = 0; i < points.count; i++ )
				placed [ i ] = shares [ pair.picks >> ( points.places [ i ] * 2 ) & 3u ];

			if ( !fitting_solve ( points, placed, from, to ) )
				break;

			pairs_color_ends ( from, to, trial );
			pairs_color_pick ( points, four, trial );

			if ( trial.error >= pair.error )
				break;

			pair = trial;

		}

		pairs_color_climb ( points, four, pair );

		if ( four && flat ) {

			color_pair trial;

			pairs_color_flat ( points, trial );

			if ( trial.error < pair.error )
				pair = trial;

		}

	}

	uint32_t ends [ 2 ];

	for ( int32_t e = 0; e < 2; e++ )
		ends [ e ] = static_cast < uint32_t > ( pair.ends [ e ] [ 0 ] << 11 | pair.ends [ e ] [ 1 ] << 5 | pair.ends [ e ] [ 2 ] );

	if ( four ? ends [ 0 ] < ends [ 1 ] : ends [ 0 ] > ends [ 1 ] ) {

		stock::swap ( ends [ 0 ], ends [ 1 ] );
		pair.picks ^= four ? 0x55555555u : 0x55555555u & ~( pair.picks >> 1 );

	}

	if ( four && ends [ 0 ] == ends [ 1 ] )
		pair.picks = 0;

	pair.picks |= clear;

	uint32_t both = ends [ 0 ] | ends [ 1 ] << 16;

	stock::bytes_copy ( out, &both, 4 );
	stock::bytes_copy ( out + 4, &pair.picks, 4 );

}

void image::pairs_single_table ( const int32_t* ends, int32_t* table ) {

	table [ 0 ] = ends [ 0 ];
	table [ 1 ] = ends [ 1 ];

	if ( ends [ 0 ] > ends [ 1 ] ) {

		for ( int32_t i = 1; i < 7; i++ )
			table [ i + 1 ] = ( ends [ 0 ] * ( 7 - i ) + ends [ 1 ] * i + 3 ) / 7;

		return;

	}

	for ( int32_t i = 1; i < 5; i++ )
		table [ i + 1 ] = ( ends [ 0 ] * ( 5 - i ) + ends [ 1 ] * i + 2 ) / 5;

	table [ 6 ] = 0;
	table [ 7 ] = 255;

}

void image::pairs_single_pick ( const uint8_t* values, int32_t stride, single_pair& pair ) {

	int32_t table [ 8 ];

	pairs_single_table ( pair.ends, table );
	pair.picks = 0;
	pair.error = 0;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		int32_t best = 256;
		uint64_t pick = 0;

		for ( int32_t k = 0; k < 8; k++ ) {

			int32_t away = stock::abs ( values [ i * stride ] - table [ k ] );

			if ( away < best ) {

				best = away;
				pick = static_cast < uint64_t > ( k );

			}

		}

		pair.picks |= pick << ( i * 3 );
		pair.error += best * best;

	}

}

void image::pairs_single_encode ( const uint8_t* values, int32_t stride, uint8_t* out ) {

	int32_t least = 255;
	int32_t most = 0;
	int32_t inner_least = 255;
	int32_t inner_most = 0;

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		int32_t value = values [ i * stride ];

		least = stock::min ( least, value );
		most = stock::max ( most, value );

		if ( value > 0 && value < 255 ) {

			inner_least = stock::min ( inner_least, value );
			inner_most = stock::max ( inner_most, value );

		}

	}

	single_pair best;

	best.ends [ 0 ] = most;
	best.ends [ 1 ] = least;
	pairs_single_pick ( values, stride, best );

	if ( best.error > 0 && inner_least <= inner_most ) {

		single_pair trial;

		trial.ends [ 0 ] = inner_least;
		trial.ends [ 1 ] = inner_most;
		pairs_single_pick ( values, stride, trial );

		if ( trial.error < best.error )
			best = trial;

	}

	bool better = true;

	for ( int32_t turn = 0; better && turn < 16 && best.error > 0; turn++ ) {

		better = false;

		for ( int32_t k = 0; k < 8; k++ ) {

			const int32_t moves [ 8 ] [ 2 ] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 }, { -1, -1 } };
			single_pair trial;

			trial.ends [ 0 ] = best.ends [ 0 ] + moves [ k ] [ 0 ];
			trial.ends [ 1 ] = best.ends [ 1 ] + moves [ k ] [ 1 ];

			if ( stock::min ( trial.ends [ 0 ], trial.ends [ 1 ] ) < 0 || stock::max ( trial.ends [ 0 ], trial.ends [ 1 ] ) > 255 )
				continue;

			pairs_single_pick ( values, stride, trial );

			if ( trial.error < best.error ) {

				best = trial;
				better = true;

			}

		}

	}

	uint64_t whole = static_cast < uint64_t > ( best.ends [ 0 ] ) | static_cast < uint64_t > ( best.ends [ 1 ] ) << 8 | best.picks << 16;

	stock::bytes_copy ( out, &whole, 8 );

}
#include "sound/formats/opus/music/music.h"
#include "sound/formats/vorbis/transform/transform.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/bits/bits.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constexpr uint8_t opus_level_odds [ 4 ] [ 2 ] [ 42 ] = {

	{ { 72, 127, 65, 129, 66, 128, 65, 128, 64, 128, 62, 128, 64, 128, 64, 128, 92, 78, 92, 79, 92, 78, 90, 79, 116, 41, 115, 40, 114, 40, 132, 26, 132, 26, 145, 17, 161, 12, 176, 10, 177, 11 }, { 24, 179, 48, 138, 54, 135, 54, 132, 53, 134, 56, 133, 55, 132, 55, 132, 61, 114, 70, 96, 74, 88, 75, 88, 87, 74, 89, 66, 91, 67, 100, 59, 108, 50, 120, 40, 122, 37, 97, 43, 78, 50 } },
	{ { 83, 78, 84, 81, 88, 75, 86, 74, 87, 71, 90, 73, 93, 74, 93, 74, 109, 40, 114, 36, 117, 34, 117, 34, 143, 17, 145, 18, 146, 19, 162, 12, 165, 10, 178, 7, 189, 6, 190, 8, 177, 9 }, { 23, 178, 54, 115, 63, 102, 66, 98, 69, 99, 74, 89, 71, 91, 73, 91, 78, 89, 86, 80, 92, 66, 93, 64, 102, 59, 103, 60, 104, 60, 117, 52, 123, 44, 138, 35, 133, 31, 97, 38, 77, 45 } },
	{ { 61, 90, 93, 60, 105, 42, 107, 41, 110, 45, 116, 38, 113, 38, 112, 38, 124, 26, 132, 27, 136, 19, 140, 20, 155, 14, 159, 16, 158, 18, 170, 13, 177, 10, 187, 8, 192, 6, 175, 9, 159, 10 }, { 21, 178, 59, 110, 71, 86, 75, 85, 84, 83, 91, 66, 88, 73, 87, 72, 92, 75, 98, 72, 105, 58, 107, 54, 115, 52, 114, 55, 112, 56, 129, 51, 132, 40, 150, 33, 140, 29, 98, 35, 77, 42 } },
	{ { 42, 121, 96, 66, 108, 43, 111, 40, 117, 44, 123, 32, 120, 36, 119, 33, 127, 33, 134, 34, 139, 21, 147, 23, 152, 20, 158, 25, 154, 26, 166, 21, 173, 16, 184, 13, 184, 10, 150, 13, 139, 15 }, { 22, 178, 63, 114, 74, 82, 84, 83, 92, 82, 103, 62, 96, 72, 96, 67, 101, 73, 107, 72, 113, 55, 118, 52, 125, 52, 118, 52, 117, 55, 135, 49, 137, 39, 157, 32, 145, 29, 97, 33, 77, 40 } }

};

constexpr uint8_t opus_level_means [ OPUS_BANDS ] = { 103, 100, 92, 85, 81, 77, 72, 70, 78, 75, 73, 71, 78, 74, 69, 72, 70, 74, 76, 71, 60 };

constexpr float opus_level_leans [ 4 ] = { 29440.0f / 32768.0f, 26112.0f / 32768.0f, 21248.0f / 32768.0f, 16384.0f / 32768.0f };

constexpr float opus_level_fades [ 4 ] = { 30147.0f / 32768.0f, 22282.0f / 32768.0f, 12124.0f / 32768.0f, 6554.0f / 32768.0f };

constexpr uint8_t opus_level_small [ 3 ] = { 2, 1, 0 };

constexpr int8_t opus_change_rows [ 4 ] [ 8 ] = { { 0, -1, 0, -1, 0, -1, 0, -1 }, { 0, -1, 0, -2, 1, 0, 1, -1 }, { 0, -2, 0, -3, 2, 0, 1, -1 }, { 0, -2, 0, -3, 3, 0, 1, -1 } };

constexpr uint8_t opus_trim_odds [ 11 ] = { 126, 124, 119, 109, 87, 41, 19, 9, 4, 2, 0 };

constexpr uint8_t opus_spread_odds [ 4 ] = { 25, 23, 2, 0 };

constexpr float opus_comb_shapes [ 3 ] [ 3 ] = { { 0.3066406250f, 0.2170410156f, 0.1296386719f }, { 0.4638671875f, 0.2680664062f, 0.0f }, { 0.7998046875f, 0.1000976562f, 0.0f } };

void sound::opus_music_open ( opus_music_plans& to ) {

	for ( int32_t i = 0; i < 4; i++ )
		opus_turning_open ( to.turnings [ i ], 120 << i );

	transform_slope ( OPUS_OVERLAP, to.slope );

}

float sound::opus_music_mean ( int32_t band ) {

	return static_cast < float > ( opus_level_means [ band ] ) / 16.0f;

}

void sound::opus_music_forget ( opus_music& of ) {

	opus_music made;

	made.outs = of.outs;
	made.channels = of.channels;
	made.first = of.first;
	made.end = of.end;

	for ( int32_t c = 0; c < 2; c++ ) {

		for ( int32_t i = 0; i < OPUS_BANDS; i++ ) {

			made.before [ c ] [ i ] = OPUS_MUSIC_QUIET;
			made.earlier [ c ] [ i ] = OPUS_MUSIC_QUIET;

		}

	}

	of = made;

}

const int8_t* sound::opus_music_row ( int32_t scale, bool brief ) {

	return opus_change_rows [ scale ] + ( brief ? 4 : 0 );

}

void sound::opus_music_coarse ( opus_music& of, opus_range& from, bool alone, int32_t scale, const float ( *wanted ) [ OPUS_BANDS ] ) {

	const uint8_t* odds = opus_level_odds [ scale ] [ alone ? 1 : 0 ];
	float lean = alone ? 0.0f : opus_level_leans [ scale ];
	float fade = alone ? 4915.0f / 32768.0f : opus_level_fades [ scale ];
	float sums [ 2 ] = { };

	for ( int32_t i = of.first; i < of.end; i++ ) {

		for ( int32_t c = 0; c < of.channels; c++ ) {

			int32_t left = from.size * 8 - opus_range_used ( from );
			int32_t at = 2 * stock::min ( i, 20 );
			float before = lean * stock::max ( of.levels [ c ] [ i ], -9.0f ) + sums [ c ];
			int32_t step = wanted ? stock::round_to_int32 ( wanted [ c ] [ i ] - before ) : 0;

			if ( left >= 15 ) {

				step = opus_range_steep ( from, static_cast < uint32_t > ( odds [ at ] ) << 7, odds [ at + 1 ] << 6, step );

			} else if ( left >= 2 ) {

				step = opus_range_pick ( from, opus_level_small, 2, step < 0 ? 1 : step > 0 ? 2 : 0 );
				step = ( step >> 1 ) ^ -( step & 1 );

			} else {

				step = left < 1 || opus_range_rare ( from, 1, step < 0 ) ? -1 : 0;

			}

			float value = static_cast < float > ( step );

			of.levels [ c ] [ i ] = before + value;
			sums [ c ] += value - fade * value;

		}

	}

}

void sound::opus_music_fine ( opus_music& of, opus_range& from, const opus_shares& shares, const float ( *wanted ) [ OPUS_BANDS ] ) {

	for ( int32_t i = of.first; i < of.end; i++ ) {

		int32_t bits = shares.fine [ i ];

		for ( int32_t c = 0; bits > 0 && c < of.channels; c++ ) {

			float& level = of.levels [ c ] [ i ];
			int32_t step = wanted ? stock::clamp ( stock::floor_to_int32 ( ( wanted [ c ] [ i ] - level + 0.5f ) * static_cast < float > ( 1 << bits ) ), 0, ( 1 << bits ) - 1 ) : 0;

			level += ( static_cast < float > ( opus_range_bits ( from, bits, static_cast < uint32_t > ( step ) ) ) + 0.5f ) / static_cast < float > ( 1 << bits ) - 0.5f;

		}

	}

}

void sound::opus_music_late ( opus_music& of, opus_range& from, const opus_shares& shares, int32_t left, const float ( *wanted ) [ OPUS_BANDS ] ) {

	for ( int32_t turn = 0; turn < 2; turn++ ) {

		for ( int32_t i = of.first; i < of.end && left >= of.channels; i++ ) {

			if ( shares.fine [ i ] >= OPUS_FINE_MOST || shares.late [ i ] != turn )
				continue;

			for ( int32_t c = 0; c < of.channels; c++ ) {

				float& level = of.levels [ c ] [ i ];

				level += ( static_cast < float > ( opus_range_bits ( from, 1, wanted && wanted [ c ] [ i ] >= level ? 1 : 0 ) ) - 0.5f ) / static_cast < float > ( 2 << shares.fine [ i ] );
				left--;

			}

		}

	}

}

void sound::opus_music_changes ( const opus_music& of, opus_range& from, bool brief, int32_t scale, int32_t* changes, bool second ) {

	int32_t bits = brief ? 2 : 4;
	int32_t used = opus_range_used ( from );
	bool chosen = scale > 0 && used + bits + 1 <= from.size * 8;
	int32_t total = from.size * 8 - ( chosen ? 1 : 0 );
	int32_t now = 0;
	int32_t any = 0;
	const int8_t* row = opus_music_row ( scale, brief );

	for ( int32_t i = of.first; i < of.end; i++ ) {

		if ( used + bits <= total ) {

			now ^= opus_range_rare ( from, bits, changes [ i ] != now ) ? 1 : 0;
			used = opus_range_used ( from );
			any |= now;

		}

		changes [ i ] = now;
		bits = brief ? 4 : 5;

	}

	if ( chosen && row [ any ] != row [ 2 + any ] && opus_range_rare ( from, 1, second ) )
		row += 2;

	for ( int32_t i = of.first; i < of.end; i++ )
		changes [ i ] = row [ changes [ i ] ];

}

void sound::opus_music_tune ( opus_range& from, opus_comb& comb ) {

	opus_comb wanted = comb;
	int32_t total = from.size * 8;

	comb = opus_comb ( );

	if ( opus_range_used ( from ) + 16 > total || !opus_range_rare ( from, 1, wanted.gain > 0.0f ) )
		return;

	uint32_t place = static_cast < uint32_t > ( wanted.period + 1 );
	int32_t octave = static_cast < int32_t > ( opus_range_even ( from, 6, static_cast < uint32_t > ( stock::bit_width ( place ) - 5 ) ) );

	comb.period = stock::max ( ( 16 << octave ) + static_cast < int32_t > ( opus_range_bits ( from, 4 + octave, place - ( 16u << octave ) ) ) - 1, OPUS_MUSIC_LEAST );
	comb.gain = OPUS_MUSIC_GAIN * static_cast < float > ( opus_range_bits ( from, 3, static_cast < uint32_t > ( stock::max ( stock::round_to_int32 ( wanted.gain / OPUS_MUSIC_GAIN ), 1 ) - 1 ) ) + 1 );

	if ( opus_range_used ( from ) + 2 <= total )
		comb.shape = opus_range_pick ( from, opus_level_small, 2, wanted.shape );

}

sound::opus_spread sound::opus_music_spread ( opus_range& from, opus_spread wanted ) {

	return opus_range_used ( from ) + 4 <= from.size * 8 ? static_cast < opus_spread > ( opus_range_pick ( from, opus_spread_odds, 5, static_cast < int32_t > ( wanted ) ) ) : opus_spread::NORMAL;

}

int32_t sound::opus_music_trim ( const opus_music& of, opus_range& from, opus_shares& shares, int32_t scale, const int32_t* boosts, int32_t trim ) {

	int32_t eighths = from.size << 6;
	int32_t rare = 6;

	for ( int32_t i = of.first; i < of.end; i++ ) {

		int32_t wide = of.channels * ( opus_edge ( i + 1 ) - opus_edge ( i ) ) << scale;
		int32_t step = stock::min ( wide << 3, stock::max ( 48, wide ) );
		int32_t bits = rare;

		while ( opus_range_eighths ( from ) + ( bits << 3 ) < eighths && shares.extra [ i ] < shares.most [ i ] && opus_range_rare ( from, bits, boosts && shares.extra [ i ] < boosts [ i ] ) ) {

			shares.extra [ i ] += step;
			eighths -= step;
			bits = 1;

		}

		if ( shares.extra [ i ] > 0 )
			rare = stock::max ( rare - 1, 2 );

	}

	return opus_range_eighths ( from ) + 48 <= eighths ? opus_range_pick ( from, opus_trim_odds, 7, trim ) : 5;

}

void sound::opus_music_fill ( const opus_music& of, float ( *values ) [ OPUS_FRAME_MOST ], const uint8_t ( *filled ) [ OPUS_BANDS ], const opus_shares& shares, int32_t scale, uint32_t seed ) {

	for ( int32_t i = of.first; i < of.end; i++ ) {

		int32_t count = opus_edge ( i + 1 ) - opus_edge ( i );
		int32_t deep = ( 1 + shares.bits [ i ] ) / ( count << scale );
		float most = 0.5f * stock::exp2 ( -0.125f * static_cast < float > ( deep ) );

		for ( int32_t c = 0; c < of.channels; c++ ) {

			float before = of.before [ c ] [ i ];
			float earlier = of.earlier [ c ] [ i ];
			float* to = values [ c ] + ( opus_edge ( i ) << scale );
			bool changed = false;

			if ( of.channels == 1 ) {

				before = stock::max ( before, of.before [ 1 ] [ i ] );
				earlier = stock::max ( earlier, of.earlier [ 1 ] [ i ] );

			}

			float gap = stock::max ( of.levels [ c ] [ i ] - stock::min ( before, earlier ), 0.0f );
			float size = stock::min ( most, 2.0f * stock::exp2 ( -gap ) * ( scale == 3 ? 1.41421356f : 1.0f ) ) / stock::sqrt ( static_cast < float > ( count << scale ) );

			for ( int32_t k = 0; k < 1 << scale; k++ ) {

				if ( filled [ c ] [ i ] >> k & 1 )
					continue;

				for ( int32_t j = 0; j < count; j++ ) {

					seed = opus_band_seed ( seed );
					to [ ( j << scale ) + k ] = seed & 0x8000 ? size : -size;

				}

				changed = true;

			}

			if ( changed )
				opus_band_level ( to, count << scale, 1.0f );

		}

	}

}

void sound::opus_music_comb ( const opus_music_plans& plans, float* values, const float* past, int32_t count, const opus_comb& from, const opus_comb& to, float sign ) {

	const float* shapes [ 2 ] = { opus_comb_shapes [ from.shape ], opus_comb_shapes [ to.shape ] };
	const opus_comb* combs [ 2 ] = { &from, &to };

	if ( from.gain == 0.0f && to.gain == 0.0f )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		float slope = i < OPUS_OVERLAP ? plans.slope [ i ] * plans.slope [ i ] : 1.0f;
		float weights [ 2 ] = { sign * ( 1.0f - slope ) * from.gain, sign * slope * to.gain };
		float sum = values [ i ];

		for ( int32_t k = 0; k < 2; k++ ) {

			const float* back = past + i - combs [ k ]->period;

			if ( weights [ k ] != 0.0f )
				sum += weights [ k ] * ( shapes [ k ] [ 0 ] * back [ 0 ] + shapes [ k ] [ 1 ] * ( back [ -1 ] + back [ 1 ] ) + shapes [ k ] [ 2 ] * ( back [ -2 ] + back [ 2 ] ) );

		}

		values [ i ] = sum;

	}

}

void sound::opus_music_sound ( opus_music& of, opus_music_plans& plans, float ( *values ) [ OPUS_FRAME_MOST ], int32_t scale, bool brief, bool silent, const opus_comb& comb, float* const* out ) {

	float bins [ 2 ] [ OPUS_FRAME_MOST ] = { };
	int32_t count = 120 << scale;
	int32_t blocks = brief ? 1 << scale : 1;
	int32_t each = count / blocks;

	for ( int32_t c = 0; c < of.channels && !silent; c++ ) {

		for ( int32_t i = of.first; i < of.end; i++ ) {

			float gain = stock::exp2 ( stock::min ( of.levels [ c ] [ i ] + opus_music_mean ( i ), OPUS_MUSIC_LOUDEST ) );

			for ( int32_t k = opus_edge ( i ) << scale; k < opus_edge ( i + 1 ) << scale; k++ )
				bins [ c ] [ k ] = values [ c ] [ k ] * gain;

		}

	}

	if ( of.outs == 2 && of.channels == 1 )
		stock::bytes_copy ( bins [ 1 ], bins [ 0 ], sizeof ( bins [ 0 ] ) );

	for ( int32_t i = 0; i < count && of.outs == 1 && of.channels == 2; i++ )
		bins [ 0 ] [ i ] = ( bins [ 0 ] [ i ] + bins [ 1 ] [ i ] ) * 0.5f;

	for ( int32_t c = 0; c < of.outs; c++ ) {

		float made [ OPUS_FRAME_MOST + OPUS_OVERLAP ] = { };
		float* to = of.past [ c ] + OPUS_MUSIC_PAST;
		float dull = of.dulls [ c ];

		stock::bytes_copy ( made, of.tails [ c ], sizeof ( of.tails [ c ] ) );

		for ( int32_t b = 0; b < blocks; b++ )
			opus_turning_back ( plans.turnings [ brief ? 0 : scale ], bins [ c ] + b, blocks, plans.slope.data ( ), made + b * each );

		stock::bytes_copy ( of.tails [ c ], made + count, sizeof ( of.tails [ c ] ) );
		stock::bytes_copy ( to, made, count * 4 );
		opus_music_comb ( plans, to, to, 120, of.last_comb, of.comb, 1.0f );

		if ( scale > 0 )
			opus_music_comb ( plans, to + 120, to + 120, count - 120, of.comb, comb, 1.0f );

		for ( int32_t i = 0; i < count; i++ ) {

			float value = to [ i ] + dull;

			dull = value * OPUS_MUSIC_EMPHASIS;
			out [ c ] [ i ] = value / 32768.0f;

		}

		of.dulls [ c ] = dull;
		stock::bytes_move ( of.past [ c ], of.past [ c ] + count, OPUS_MUSIC_PAST * 4 );

	}

	of.last_comb = scale > 0 ? comb : of.comb;
	of.comb = comb;

}

void sound::opus_music_guess ( opus_music& of, opus_music_plans& plans, int32_t scale, float* const* out ) {

	float values [ 2 ] [ OPUS_FRAME_MOST ] = { };

	for ( int32_t c = 0; c < of.channels; c++ ) {

		for ( int32_t i = of.first; i < of.end; i++ ) {

			int32_t count = ( opus_edge ( i + 1 ) - opus_edge ( i ) ) << scale;
			float* to = values [ c ] + ( opus_edge ( i ) << scale );

			for ( int32_t k = 0; k < count; k++ ) {

				of.seed = opus_band_seed ( of.seed );
				to [ k ] = static_cast < float > ( static_cast < int32_t > ( of.seed ) >> 20 );

			}

			opus_band_level ( to, count, 1.0f );
			of.levels [ c ] [ i ] = stock::max ( of.levels [ c ] [ i ] - ( of.lost > 0 ? 0.5f : 1.5f ), OPUS_MUSIC_QUIET );

		}

	}

	of.lost++;
	opus_music_sound ( of, plans, values, scale, false, false, of.comb, out );

}

void sound::opus_music_read ( opus_music& of, opus_music_plans& plans, opus_range* given, int32_t length, int32_t scale, float* const* out ) {

	if ( !given || length <= 1 ) {

		opus_music_guess ( of, plans, scale, out );

		return;

	}

	float values [ 2 ] [ OPUS_FRAME_MOST ] = { };
	uint8_t filled [ 2 ] [ OPUS_BANDS ] = { };
	int32_t changes [ OPUS_BANDS ] = { };
	opus_range& from = *given;
	opus_shares shares;
	opus_comb comb;
	int32_t total = length * 8;
	int32_t used = opus_range_used ( from );
	bool silent = used >= total || ( used == 1 && opus_range_rare ( from, 15 ) );

	for ( int32_t i = 0; i < OPUS_BANDS && of.channels == 1; i++ )
		of.levels [ 0 ] [ i ] = stock::max ( of.levels [ 0 ] [ i ], of.levels [ 1 ] [ i ] );

	if ( silent )
		from.total += total - opus_range_used ( from );

	if ( of.first == 0 )
		opus_music_tune ( from, comb );

	bool brief = scale > 0 && opus_range_used ( from ) + 3 <= total && opus_range_rare ( from, 3 );
	bool alone = opus_range_used ( from ) + 3 <= total && opus_range_rare ( from, 3 );

	opus_music_coarse ( of, from, alone, scale );
	opus_music_changes ( of, from, brief, scale, changes );

	opus_spread spread = opus_music_spread ( from );

	opus_shares_most ( shares, scale, of.channels );

	int32_t trim = opus_music_trim ( of, from, shares, scale );
	int32_t left = ( total << 3 ) - opus_range_eighths ( from ) - 1;
	int32_t kept = brief && scale >= 2 && left >= ( scale + 2 ) << 3 ? 8 : 0;

	opus_shares_make ( shares, from, of.first, of.end, trim, left - kept, scale, of.channels );
	opus_music_fine ( of, from, shares );
	opus_bands_read ( from, shares, values, of.channels, of.first, of.end, brief, spread, changes, ( total << 3 ) - kept, scale, of.seed, filled );

	bool fill = kept > 0 && opus_range_bits ( from, 1 ) != 0;

	opus_music_late ( of, from, shares, total - opus_range_used ( from ) );

	if ( fill )
		opus_music_fill ( of, values, filled, shares, scale, of.seed );

	for ( int32_t c = 0; c < of.channels && silent; c++ )
		for ( int32_t i = 0; i < OPUS_BANDS; i++ )
			of.levels [ c ] [ i ] = OPUS_MUSIC_QUIET;

	opus_music_sound ( of, plans, values, scale, brief, silent, comb, out );

	if ( of.channels == 1 )
		stock::bytes_copy ( of.levels [ 1 ], of.levels [ 0 ], sizeof ( of.levels [ 0 ] ) );

	for ( int32_t c = 0; c < 2; c++ ) {

		for ( int32_t i = 0; i < OPUS_BANDS; i++ ) {

			bool out_of = i < of.first || i >= of.end;

			if ( !brief )
				of.earlier [ c ] [ i ] = of.before [ c ] [ i ];

			of.before [ c ] [ i ] = out_of ? OPUS_MUSIC_QUIET : brief ? stock::min ( of.before [ c ] [ i ], of.levels [ c ] [ i ] ) : of.levels [ c ] [ i ];

			if ( out_of ) {

				of.levels [ c ] [ i ] = 0.0f;
				of.earlier [ c ] [ i ] = OPUS_MUSIC_QUIET;

			}

		}

	}

	of.seed = from.span;
	of.lost = 0;

}
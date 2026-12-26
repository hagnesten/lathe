#include "sound/formats/opus/judging/judging.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

float sound::opus_judge_bark ( float frequency ) {

	float high = frequency / 7500.0f;

	return 13.0f * stock::atan ( 0.00076f * frequency ) + 3.5f * stock::atan ( high * high );

}

float sound::opus_judge_quiet ( float frequency ) {

	float thousands = stock::max ( frequency / 1000.0f, 0.1f );
	float near = thousands - 3.3f;
	float level = 3.64f * stock::pow ( thousands, -0.8f ) - 6.5f * stock::exp ( -0.6f * near * near ) + 0.001f * thousands * thousands * thousands * thousands;

	return stock::pow ( 10.0f, ( stock::min ( level, OPUS_JUDGE_QUIET_MOST ) - 6.0f ) * 0.1f );

}

void sound::opus_judge_open ( opus_judge& to ) {

	int32_t part = -1;

	opus_turning_open ( to.turning, OPUS_JUDGE_HEARD * 2 );
	to.window.resize ( OPUS_JUDGE_HEARD );
	to.parts.resize ( OPUS_JUDGE_BINS );

	for ( int32_t i = 0; i < OPUS_JUDGE_HEARD; i++ )
		to.window [ i ] = ( 1.0f - stock::cos ( static_cast < float > ( stock::tau ) * ( static_cast < float > ( i ) + 0.5f ) / OPUS_JUDGE_HEARD ) ) * 2.0f / OPUS_JUDGE_HEARD * 0.81649658f;

	for ( int32_t k = 0; k < OPUS_JUDGE_BINS; k++ ) {

		float bark = opus_judge_bark ( static_cast < float > ( k ) * 25.0f );

		if ( part < 0 || bark >= to.starts [ part ] + OPUS_JUDGE_WIDE ) {

			part++;
			to.starts [ part ] = bark;
			to.quiet [ part ] = opus_judge_quiet ( static_cast < float > ( k ) * 25.0f );
			to.gains [ part ] = 1.0f + OPUS_MUSIC_EMPHASIS * OPUS_MUSIC_EMPHASIS - 2.0f * OPUS_MUSIC_EMPHASIS * stock::cos ( static_cast < float > ( stock::tau * k / OPUS_JUDGE_HEARD ) );

		}

		to.parts [ k ] = static_cast < uint8_t > ( part );

	}

	to.count = part + 1;

}

float sound::opus_judge_attack ( const float* values ) {

	float cells [ OPUS_JUDGE_CELLS ] = { };
	float masks [ OPUS_JUDGE_CELLS ] = { };
	float mask = 0.0f;
	float mean = 0.0f;
	float sum = 0.0f;

	for ( int32_t j = 0; j < OPUS_JUDGE_CELLS; j++ ) {

		cells [ j ] = OPUS_JUDGE_FLOOR;

		for ( int32_t i = 0; i < OPUS_JUDGE_CELL; i++ )
			cells [ j ] += values [ j * OPUS_JUDGE_CELL + i ] * values [ j * OPUS_JUDGE_CELL + i ];

		mean += cells [ j ] / OPUS_JUDGE_CELLS;
		mask = stock::max ( mask * 0.7f, cells [ j ] );
		masks [ j ] = mask;

	}

	mask = 0.0f;

	for ( int32_t j = OPUS_JUDGE_CELLS - 1; j >= 0; j-- ) {

		mask = stock::max ( mask * 0.25f, cells [ j ] );
		sum += stock::max ( stock::log2 ( mean / stock::max ( mask, masks [ j ] ) ), 0.0f );

	}

	return sum / OPUS_JUDGE_CELLS;

}

float sound::opus_judge_alike ( const float* values, int32_t count, int32_t period ) {

	float across = 0.0f;
	float here = 1.0f;
	float back = 1.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		across += values [ i ] * values [ i - period ];
		here += values [ i ] * values [ i ];
		back += values [ i - period ] * values [ i - period ];

	}

	return across / stock::sqrt ( here * back );

}

sound::opus_comb sound::opus_judge_comb ( const float* values, const opus_comb& before ) {

	float slow [ OPUS_JUDGE_SLOW + OPUS_JUDGE_SPAN / 4 ];
	float alike [ OPUS_JUDGE_SLOW ] = { };
	int32_t best = 0;
	opus_comb comb;

	for ( int32_t i = -OPUS_JUDGE_SLOW; i < OPUS_JUDGE_SPAN / 4; i++ )
		slow [ OPUS_JUDGE_SLOW + i ] = values [ 4 * i ] + values [ 4 * i + 1 ] + values [ 4 * i + 2 ] + values [ 4 * i + 3 ];

	for ( int32_t lag = 5; lag < OPUS_JUDGE_SLOW; lag++ ) {

		alike [ lag ] = opus_judge_alike ( slow + OPUS_JUDGE_SLOW + OPUS_OVERLAP / 4, OPUS_FRAME_MOST / 4, lag );

		if ( before.gain > 0.0f && stock::abs ( 4 * lag - before.period ) <= 4 )
			alike [ lag ] += 0.05f;

		if ( alike [ lag ] > alike [ best ] )
			best = lag;

	}

	for ( int32_t part = 6; part > 1; part-- ) {

		int32_t near = best / part;

		for ( int32_t lag = stock::max ( near - 1, 5 ); lag <= near + 1; lag++ ) {

			if ( alike [ lag ] <= 0.85f * alike [ best ] )
				continue;

			best = lag;
			part = 1;

			break;

		}

	}

	float most = 0.0f;

	for ( int32_t period = stock::max ( 4 * best - 4, 20 ); period <= stock::min ( 4 * best + 4, OPUS_JUDGE_PERIOD_MOST ); period++ ) {

		float found = opus_judge_alike ( values + OPUS_OVERLAP, OPUS_FRAME_MOST, period );

		if ( found <= most )
			continue;

		most = found;
		comb.period = period;

	}

	if ( most < OPUS_JUDGE_ALIKE )
		return opus_comb ( );

	comb.gain = OPUS_MUSIC_GAIN * static_cast < float > ( stock::clamp ( stock::round_to_int32 ( most * OPUS_JUDGE_COMB / OPUS_MUSIC_GAIN ), 1, 8 ) );

	return comb;

}

float sound::opus_judge_length ( const float* values, int32_t count ) {

	float sum = OPUS_BAND_LEAST;

	for ( int32_t i = 0; i < count; i++ )
		sum += values [ i ] * values [ i ];

	return stock::sqrt ( sum );

}

float sound::opus_judge_cost ( const float* values, int32_t count, int32_t change, bool brief ) {

	float work [ OPUS_BAND_MOST ];
	float sum = 0.0f;
	int32_t first = brief && change < 0 ? OPUS_JUDGE_SCALE : 0;

	stock::bytes_copy ( work, values, count * 4 );

	for ( int32_t i = first; i < first + stock::abs ( change ) && ( count >> i & 1 ) == 0; i++ )
		opus_band_pairs ( work, count >> i, 1 << i );

	for ( int32_t i = 0; i < count; i++ )
		sum += stock::abs ( work [ i ] );

	return static_cast < float > ( count ) * stock::log2 ( ( sum + OPUS_BAND_LEAST ) / opus_judge_length ( values, count ) );

}

bool sound::opus_judge_changes ( const float ( *bins ) [ OPUS_FRAME_MOST ], int32_t channels, int32_t end, bool brief, int32_t* changes ) {

	const int8_t* row = opus_music_row ( OPUS_JUDGE_SCALE, brief );
	float least = 0.0f;
	bool second = false;

	for ( int32_t s = 0; s < 2; s++ ) {

		float totals [ 2 ] = { 0.0f, 0.0f };
		uint32_t paths [ 2 ] = { 0, 0 };
		float turn = brief ? 2.0f : 4.0f;

		totals [ 1 ] = turn;

		for ( int32_t i = 0; i < end; i++ ) {

			int32_t at = opus_edge ( i ) << OPUS_JUDGE_SCALE;
			int32_t count = ( opus_edge ( i + 1 ) << OPUS_JUDGE_SCALE ) - at;
			float reached [ 2 ] = { };
			uint32_t gone [ 2 ] = { };

			for ( uint32_t k = 0; k < 2; k++ ) {

				bool crossed = totals [ 1 - k ] + turn < totals [ k ] && i > 0;

				reached [ k ] = crossed ? totals [ 1 - k ] + turn : totals [ k ];
				gone [ k ] = ( crossed ? paths [ 1 - k ] : paths [ k ] ) | k << i;

				for ( int32_t c = 0; c < channels; c++ )
					reached [ k ] += OPUS_JUDGE_SAVED * opus_judge_cost ( bins [ c ] + at, count, row [ 2 * s + static_cast < int32_t > ( k ) ], brief );

			}

			for ( int32_t k = 0; k < 2; k++ ) {

				totals [ k ] = reached [ k ];
				paths [ k ] = gone [ k ];

			}

			turn = brief ? 4.0f : 5.0f;

		}

		int32_t best = totals [ 1 ] < totals [ 0 ] ? 1 : 0;

		if ( s == 1 && totals [ best ] >= least )
			break;

		least = totals [ best ];
		second = s == 1;

		for ( int32_t i = 0; i < end; i++ )
			changes [ i ] = static_cast < int32_t > ( paths [ best ] >> i & 1 );

	}

	return second;

}

sound::opus_spread sound::opus_judge_spread ( const float ( *bins ) [ OPUS_FRAME_MOST ], int32_t channels, int32_t end ) {

	float flat = 0.0f;
	float weight = 0.0f;

	for ( int32_t c = 0; c < channels; c++ ) {

		for ( int32_t i = 8; i < end; i++ ) {

			int32_t at = opus_edge ( i ) << OPUS_JUDGE_SCALE;
			int32_t count = ( opus_edge ( i + 1 ) << OPUS_JUDGE_SCALE ) - at;
			float sum = 0.0f;

			for ( int32_t k = at; k < at + count; k++ )
				sum += stock::abs ( bins [ c ] [ k ] );

			sum /= opus_judge_length ( bins [ c ] + at, count );
			flat += sum * sum / static_cast < float > ( count );
			weight += 1.0f;

		}

	}

	flat /= weight;

	return flat < 0.25f ? opus_spread::NONE : flat < 0.4f ? opus_spread::LIGHT : flat < 0.6f ? opus_spread::NORMAL : opus_spread::HEAVY;

}

void sound::opus_judge_masks ( opus_judge& of, const float* values, float* masks ) {

	float sums [ OPUS_JUDGE_PARTS ] = { };
	float logs [ OPUS_JUDGE_PARTS ] = { };
	float loud [ OPUS_JUDGE_PARTS ] = { };
	int32_t counts [ OPUS_JUDGE_PARTS ] = { };
	float* work = of.turning.work.data ( );

	for ( int32_t i = 0; i < OPUS_JUDGE_HEARD; i++ ) {

		work [ 2 * i ] = values [ i ] * of.window [ i ];
		work [ 2 * i + 1 ] = 0.0f;

	}

	opus_turning_circle ( of.turning );

	for ( int32_t k = 0; k < OPUS_JUDGE_BINS; k++ ) {

		float power = work [ 2 * k ] * work [ 2 * k ] + work [ 2 * k + 1 ] * work [ 2 * k + 1 ] + 1.0e-6f;
		int32_t part = of.parts [ k ];

		sums [ part ] += power;
		logs [ part ] += stock::log2 ( power );
		counts [ part ]++;

	}

	for ( int32_t p = 0; p < of.count; p++ ) {

		float count = static_cast < float > ( counts [ p ] );
		float flat = logs [ p ] / count - stock::log2 ( sums [ p ] / count );
		float tone = counts [ p ] < 4 ? 0.5f : stock::clamp ( flat * -0.15f, 0.0f, 1.0f );

		loud [ p ] = stock::log2 ( sums [ p ] ) - ( tone * ( 14.5f + of.starts [ p ] ) + ( 1.0f - tone ) * 5.5f ) / 3.01f;

	}

	for ( int32_t p = 0; p < of.count; p++ ) {

		float sum = 0.0f;

		for ( int32_t k = 0; k < of.count; k++ ) {

			float away = of.starts [ p ] - of.starts [ k ];

			sum += stock::exp2 ( loud [ k ] - ( away > 0.0f ? 4.0f * away : -9.0f * away ) );

		}

		masks [ p ] = stock::max ( sum, of.quiet [ p ] ) * of.gains [ p ] / static_cast < float > ( counts [ p ] );

	}

}

void sound::opus_judge_needs ( const opus_judge& of, const float* bins, const float* masks, int32_t end, float* needs ) {

	for ( int32_t i = 0; i < end; i++ ) {

		int32_t at = opus_edge ( i ) << OPUS_JUDGE_SCALE;
		int32_t count = ( opus_edge ( i + 1 ) << OPUS_JUDGE_SCALE ) - at;
		int32_t last = of.parts [ stock::min ( at + count, OPUS_JUDGE_BINS - 1 ) ];
		float length = opus_judge_length ( bins + at, count );
		float wide = static_cast < float > ( count );
		float votes = static_cast < float > ( last - of.parts [ at ] + 1 );
		float mask = 0.0f;
		float sum = 0.0f;

		for ( int32_t k = at; k < at + count; k++ )
			sum += stock::abs ( bins [ k ] );

		for ( int32_t p = of.parts [ at ]; p <= last; p++ )
			mask += 1.0f / ( masks [ p ] * votes );

		float flat = stock::log2 ( sum * sum / ( length * length * wide * 0.6366f ) + 0.001f );
		float over = stock::log2 ( length ) + 0.5f * stock::log2 ( mask / wide );

		needs [ i ] = stock::max ( needs [ i ], over + OPUS_JUDGE_SPARSE * flat - 0.5f * stock::log2 ( wide / votes ) );

	}

}

bool sound::opus_judge_apart ( const float ( *bins ) [ OPUS_FRAME_MOST ], int32_t end ) {

	float gain = 0.0f;

	for ( int32_t i = 0; i < end; i++ ) {

		int32_t at = opus_edge ( i ) << OPUS_JUDGE_SCALE;
		int32_t to = opus_edge ( i + 1 ) << OPUS_JUDGE_SCALE;
		float left = 1.0f / opus_judge_length ( bins [ 0 ] + at, to - at );
		float right = 1.0f / opus_judge_length ( bins [ 1 ] + at, to - at );
		float count = static_cast < float > ( to - at );
		float sums [ 4 ] = { };

		for ( int32_t k = at; k < to; k++ ) {

			float a = bins [ 0 ] [ k ] * left;
			float b = bins [ 1 ] [ k ] * right;

			sums [ 0 ] += stock::abs ( a );
			sums [ 1 ] += stock::abs ( b );
			sums [ 2 ] += stock::abs ( a + b ) * 0.70710678f;
			sums [ 3 ] += stock::abs ( a - b ) * 0.70710678f;

		}

		for ( float& sum : sums )
			sum = stock::log2 ( sum / stock::sqrt ( count ) + OPUS_JUDGE_FAINT );

		gain += count * ( sums [ 2 ] + sums [ 3 ] - sums [ 0 ] - sums [ 1 ] ) + OPUS_JUDGE_ANGLE;

	}

	return gain > 0.0f;

}
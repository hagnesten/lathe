#include "sound/speech/listening/listening.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void sound::listening_begin ( listener& of ) {

	of = listener ( );
	transform_prepare ( of.plan, SPEECH_HOP * 2 );
	transform_slope ( TALKING_OVERLAP, of.slope );

}

float sound::listening_hiss ( listener& of ) {

	of.hiss = of.hiss * 1664525u + 1013904223u;

	return of.hiss & 0x80000000u ? 1.0f : -1.0f;

}

int32_t sound::listening_take ( stock::odds_reader& in, speech_odds& odds, int32_t band_class, int32_t near ) {

	int32_t low = stock::max ( 0, ( band_class - 3 ) / 2 );
	int32_t steps = 0;

	if ( !in.bit ( odds.zero [ band_class ] [ near ] ) )
		return 0;

	bool minus = in.plain ( 1 ) != 0;

	while ( steps < SPEECH_STEPS && in.bit ( odds.more [ band_class - low * 2 ] ) )
		steps++;

	int32_t size = 1 + static_cast < int32_t > ( steps < SPEECH_STEPS ? ( static_cast < uint32_t > ( steps ) << low ) + in.plain ( low ) : in.plain ( 15 ) );

	return minus ? -size : size;

}

void sound::listening_fill ( listener& of, int32_t band, float level, float step, bool coded ) {

	int32_t from = speech_edges [ band ];
	int32_t to = speech_edges [ band + 1 ];
	float left = level * level * static_cast < float > ( to - from );
	int32_t zeros = 0;

	for ( int32_t i = from; i < to; i++ ) {

		left -= of.spectrum [ i ] * of.spectrum [ i ];
		zeros += of.spectrum [ i ] == 0.0f ? 1 : 0;

	}

	if ( zeros == 0 || left <= 0.0f )
		return;

	float size = stock::sqrt ( left / static_cast < float > ( zeros ) );

	if ( coded )
		size = stock::min ( size, step * 0.5f ) * 0.5f;

	for ( int32_t i = from; i < to; i++ )
		if ( of.spectrum [ i ] == 0.0f )
			of.spectrum [ i ] = size * listening_hiss ( of );

}

void sound::listening_frame ( listener& of, const uint8_t* bytes, int32_t size, float* out ) {

	stock::odds_reader coded ( bytes, size );
	speech_odds odds;
	int32_t levels [ SPEECH_BANDS ] = { };
	int32_t coarse = static_cast < int32_t > ( coded.plain ( 6 ) );

	of.missed = 0;
	bands_take ( coded, odds, levels );

	for ( int32_t b = 0; b < SPEECH_BANDS; b++ ) {

		int32_t step = bands_step ( levels, b, coarse );
		int32_t band_class = levels [ b ] > 0 ? bands_class ( levels [ b ], step ) : -1;
		float step_size = bands_step_size ( step );
		int32_t last = 0;
		int32_t before = 0;

		for ( int32_t i = speech_edges [ b ]; i < speech_edges [ b + 1 ]; i++ ) {

			int32_t whole = band_class >= 0 ? listening_take ( coded, odds, band_class, stock::min ( last + before, SPEECH_NEAR - 1 ) ) : 0;

			of.spectrum [ i ] = static_cast < float > ( whole ) * step_size;
			before = last;
			last = whole < 0 ? -whole : whole;

		}

		if ( levels [ b ] > 0 )
			listening_fill ( of, b, bands_level_size ( levels [ b ] ), step_size, band_class >= 0 );

	}

	listening_play ( of, out );

}

void sound::listening_miss ( listener& of, float* out ) {

	of.missed++;

	for ( float& one : of.spectrum )
		one = of.missed > LISTENING_MISSED_MOST ? 0.0f : one * LISTENING_FADE * listening_hiss ( of );

	listening_play ( of, out );

}

void sound::listening_play ( listener& of, float* out ) {

	transform_inverse ( of.plan, of.spectrum, of.block );
	transform_window ( of.block, SPEECH_HOP * 2, of.slope.data ( ), TALKING_OVERLAP, of.slope.data ( ), TALKING_OVERLAP );

	for ( int32_t i = 0; i < SPEECH_HOP; i++ )
		out [ i ] = stock::clamp ( of.tail [ i ] + of.block [ i ], -1.0f, 1.0f );

	stock::bytes_copy ( of.tail, of.block + SPEECH_HOP, sizeof ( of.tail ) );

}
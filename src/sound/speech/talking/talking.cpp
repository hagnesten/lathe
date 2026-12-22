#include "sound/speech/talking/talking.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void sound::talking_begin ( talker& of ) {

	of = talker ( );
	transform_prepare ( of.plan, SPEECH_HOP * 2 );
	transform_slope ( TALKING_OVERLAP, of.slope );

}

float sound::talking_loudness ( const float* samples ) {

	float power = 0.0f;

	for ( int32_t i = 0; i < SPEECH_HOP; i++ )
		power += samples [ i ] * samples [ i ];

	return stock::sqrt ( power / static_cast < float > ( SPEECH_HOP ) );

}

void sound::talking_put ( stock::odds_writer& out, speech_odds& odds, int32_t band_class, int32_t near, int32_t value ) {

	int32_t size = value < 0 ? -value : value;
	int32_t low = stock::max ( 0, ( band_class - 3 ) / 2 );
	int32_t steps = ( size - 1 ) >> low;

	out.bit ( odds.zero [ band_class ] [ near ], size > 0 );

	if ( size == 0 )
		return;

	out.plain ( value < 0 ? 1u : 0u, 1 );

	for ( int32_t i = 0; i < stock::min ( steps, SPEECH_STEPS ); i++ )
		out.bit ( odds.more [ band_class - low * 2 ], true );

	if ( steps >= SPEECH_STEPS )
		out.plain ( static_cast < uint32_t > ( size - 1 ), 15 );
	else
		out.bit ( odds.more [ band_class - low * 2 ], false );

	if ( steps < SPEECH_STEPS )
		out.plain ( static_cast < uint32_t > ( size - 1 ) & ( ( 1u << low ) - 1u ), low );

}

void sound::talking_try ( const talker& of, const int32_t* levels, int32_t coarse, stock::list < uint8_t >& out ) {

	stock::odds_writer coded;
	speech_odds odds;

	coded.plain ( static_cast < uint32_t > ( coarse ), 6 );
	bands_put ( coded, odds, levels );

	for ( int32_t b = 0; b < SPEECH_BANDS; b++ ) {

		int32_t step = bands_step ( levels, b, coarse );
		int32_t band_class = levels [ b ] > 0 ? bands_class ( levels [ b ], step ) : -1;
		float share = 1.0f / bands_step_size ( step );
		int32_t last = 0;
		int32_t before = 0;

		for ( int32_t i = speech_edges [ b ]; i < speech_edges [ b + 1 ] && band_class >= 0; i++ ) {

			float size = stock::min ( stock::abs ( of.spectrum [ i ] ) * share + TALKING_ROUND, static_cast < float > ( SPEECH_PEAK ) );
			int32_t whole = static_cast < int32_t > ( size );

			talking_put ( coded, odds, band_class, stock::min ( last + before, SPEECH_NEAR - 1 ), of.spectrum [ i ] < 0.0f ? -whole : whole );
			before = last;
			last = whole;

		}

	}

	coded.finish ( );
	out = stock::move ( coded.bytes );

}

void sound::talking_frame ( talker& of, const float* samples, int32_t bytes_most, stock::list < uint8_t >& out ) {

	int32_t levels [ SPEECH_BANDS ] = { };
	int32_t most = stock::clamp ( bytes_most, TALKING_LEAST, TALKING_MOST );
	int32_t fine = 0;
	int32_t coarse = SPEECH_COARSE_MOST;

	stock::bytes_copy ( of.block, of.before, sizeof ( of.before ) );

	for ( int32_t i = 0; i < SPEECH_HOP; i++ )
		of.before [ i ] = samples [ i ] >= -1.0f && samples [ i ] <= 1.0f ? samples [ i ] : samples [ i ] > 1.0f ? 1.0f : samples [ i ] < -1.0f ? -1.0f : 0.0f;

	stock::bytes_copy ( of.block + SPEECH_HOP, of.before, sizeof ( of.before ) );
	transform_window ( of.block, SPEECH_HOP * 2, of.slope.data ( ), TALKING_OVERLAP, of.slope.data ( ), TALKING_OVERLAP );
	transform_forward ( of.plan, of.block, of.spectrum );
	bands_levels ( of.spectrum, levels );

	while ( fine < coarse ) {

		int32_t middle = ( fine + coarse ) / 2;

		talking_try ( of, levels, middle, out );

		if ( out.count ( ) <= most )
			coarse = middle;
		else
			fine = middle + 1;

	}

	talking_try ( of, levels, coarse, out );

}
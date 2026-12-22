#include "sound/speech/bands/bands.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

constinit const int16_t sound::speech_edges [ SPEECH_BANDS + 1 ] = { 0, 4, 8, 12, 16, 20, 24, 28, 32, 38, 44, 52, 60, 70, 82, 96, 112, 132, 156, 184, 218, 258, 306, 362, 430, 512 };

constinit const uint16_t speech_zero_odds [ SPEECH_CLASSES ] = { 2990, 2474, 1966, 1516, 1143, 848, 618, 448, 322, 230, 164, 117 };

constinit const uint16_t speech_last_odds [ SPEECH_CLASSES ] = { 3633, 3219, 2720, 2202, 1720, 1311, 979, 721, 524, 377, 270, 193 };

sound::speech_odds::speech_odds ( ) {

	for ( int32_t i = 0; i < SPEECH_NEAR; i++ ) {

		level_moved [ i ] = ODDS_ONE / 4;
		level_up [ i ] = ODDS_ONE / 2;

	}

	for ( uint16_t& one : level_more )
		one = ODDS_ONE / 2;

	for ( int32_t c = 0; c < SPEECH_CLASSES; c++ ) {

		more [ c ] = speech_last_odds [ c ];

		for ( uint16_t& one : zero [ c ] )
			one = speech_zero_odds [ c ];

	}

}

void sound::bands_levels ( const float* spectrum, int32_t* levels ) {

	for ( int32_t b = 0; b < SPEECH_BANDS; b++ ) {

		double power = 0.0;

		for ( int32_t i = speech_edges [ b ]; i < speech_edges [ b + 1 ]; i++ )
			power += static_cast < double > ( spectrum [ i ] ) * static_cast < double > ( spectrum [ i ] );

		power /= speech_edges [ b + 1 ] - speech_edges [ b ];
		levels [ b ] = power > 1.0e-14 ? stock::clamp ( static_cast < int32_t > ( stock::floor ( stock::log2 ( power ) + 0.5 ) ) + SPEECH_LEVEL_ZERO, 0, SPEECH_LEVELS - 1 ) : 0;

	}

}

void sound::bands_put ( stock::odds_writer& out, speech_odds& odds, const int32_t* levels ) {

	int32_t near = 0;

	out.plain ( static_cast < uint32_t > ( levels [ 0 ] ), 6 );

	for ( int32_t b = 1; b < SPEECH_BANDS; b++ ) {

		int32_t moved = levels [ b ] - levels [ b - 1 ];
		int32_t size = moved < 0 ? -moved : moved;

		out.bit ( odds.level_moved [ near ], moved != 0 );

		if ( moved != 0 )
			out.bit ( odds.level_up [ near ], moved > 0 );

		for ( int32_t i = 1; i < size; i++ )
			out.bit ( odds.level_more [ stock::min ( i, SPEECH_LEAPS ) - 1 ], true );

		if ( moved != 0 )
			out.bit ( odds.level_more [ stock::min ( size, SPEECH_LEAPS ) - 1 ], false );

		near = stock::min ( size, SPEECH_NEAR - 1 );

	}

}

void sound::bands_take ( stock::odds_reader& in, speech_odds& odds, int32_t* levels ) {

	int32_t near = 0;

	levels [ 0 ] = static_cast < int32_t > ( in.plain ( 6 ) );

	for ( int32_t b = 1; b < SPEECH_BANDS; b++ ) {

		int32_t size = in.bit ( odds.level_moved [ near ] ) ? 1 : 0;
		bool up = size > 0 && in.bit ( odds.level_up [ near ] );

		while ( size > 0 && size < SPEECH_LEVELS && in.bit ( odds.level_more [ stock::min ( size, SPEECH_LEAPS ) - 1 ] ) )
			size++;

		levels [ b ] = stock::clamp ( levels [ b - 1 ] + ( up ? size : -size ), 0, SPEECH_LEVELS - 1 );
		near = stock::min ( size, SPEECH_NEAR - 1 );

	}

}

int32_t sound::bands_step ( const int32_t* levels, int32_t band, int32_t coarse ) {

	int32_t below = levels [ stock::max ( band - 1, 0 ) ];
	int32_t above = levels [ stock::min ( band + 1, SPEECH_BANDS - 1 ) ];

	return ( below + levels [ band ] * 2 + above ) * 5 / 16 + coarse;

}

int32_t sound::bands_class ( int32_t level, int32_t step ) {

	int32_t over = level * 2 - step;

	return over < -3 ? -1 : stock::min ( ( over + 3 ) / 2, SPEECH_CLASSES - 1 );

}

float sound::bands_level_size ( int32_t level ) {

	return stock::exp2 ( static_cast < float > ( level - SPEECH_LEVEL_ZERO ) * 0.5f );

}

float sound::bands_step_size ( int32_t step ) {

	return stock::exp2 ( static_cast < float > ( step - SPEECH_LEVEL_ZERO * 2 ) * 0.25f );

}
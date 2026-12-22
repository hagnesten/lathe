#include "sound/analysis/onsets/onsets.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

bool sound::onsets_start ( onsets& ear, int32_t sample_rate ) {

	int32_t size = FOURIER_LEAST;

	while ( size < static_cast < int32_t > ( ONSETS_SIZE_SECONDS * sample_rate ) )
		size *= 2;

	if ( !fourier_prepare ( ear.plan, size ) )
		return false;

	fourier_window ( size, ear.window );
	ear.held.resize ( size );
	ear.block.resize ( size );
	ear.real.resize ( fourier_bins ( ear.plan ) );
	ear.imaginary.resize ( fourier_bins ( ear.plan ) );
	ear.sample_rate = sample_rate;
	ear.step = size / ONSETS_SHARE;
	ear.window_power = 0.0f;

	for ( float& each : ear.held )
		each = 0.0f;

	for ( float each : ear.window )
		ear.window_power += each * each;

	double highest = stock::min ( ONSETS_HIGHEST, sample_rate * 0.45 );
	double ratio = stock::log ( highest / ONSETS_LOWEST ) / ONSETS_BANDS;

	for ( int32_t b = 0; b <= ONSETS_BANDS; b++ ) {

		int32_t bin = static_cast < int32_t > ( ONSETS_LOWEST * stock::exp ( ratio * b ) * size / sample_rate + 0.5 );

		ear.edges [ b ] = b == 0 ? stock::max ( bin, 1 ) : stock::max ( bin, ear.edges [ b - 1 ] + 1 );

	}

	return true;

}

void sound::onsets_take ( onsets& ear, const float* samples, int32_t frames ) {

	int32_t size = ear.plan.size;

	for ( int32_t at = 0; at < frames; ) {

		int32_t count = stock::min ( frames - at, ear.step - ear.filled );
		int32_t into = size - ear.step + ear.filled;

		for ( int32_t i = 0; i < count; i++ )
			ear.held [ into + i ] = samples [ at + i ];

		at += count;
		ear.filled += count;
		ear.frame += count;

		if ( ear.filled < ear.step )
			continue;

		onsets_measure ( ear );
		onsets_weigh ( ear );
		ear.filled = 0;

		for ( int32_t i = 0; i < size - ear.step; i++ )
			ear.held [ i ] = ear.held [ i + ear.step ];

	}

}

void sound::onsets_measure ( onsets& ear ) {

	for ( int32_t i = 0; i < ear.plan.size; i++ )
		ear.block [ i ] = ear.held [ i ] * ear.window [ i ];

	fourier_forward ( ear.plan, ear.block.data ( ), ear.real.data ( ), ear.imaginary.data ( ) );

	float scale = 2.0f / ( static_cast < float > ( ear.plan.size ) * ear.window_power );

	for ( int32_t b = 0; b < ONSETS_BANDS; b++ ) {

		float power = 0.0f;

		for ( int32_t i = ear.edges [ b ]; i < ear.edges [ b + 1 ] && i < ear.real.count ( ); i++ )
			power += ear.real [ i ] * ear.real [ i ] + ear.imaginary [ i ] * ear.imaginary [ i ];

		ear.bands [ b ] = stock::sqrt ( power * scale );

	}

}

void sound::onsets_weigh ( onsets& ear ) {

	float usual = 0.0f;

	ear.rise = 0.0f;

	for ( int32_t b = 0; b < ONSETS_BANDS; b++ ) {

		float now = static_cast < float > ( stock::log ( 1.0 + static_cast < double > ( ONSETS_STRENGTH * ear.bands [ b ] ) ) );

		ear.rise += stock::max ( now - ear.before [ b ], 0.0f ) / ONSETS_BANDS;
		ear.before [ b ] = now;

	}

	for ( float each : ear.past )
		usual += each / ONSETS_PAST;

	bool over = ear.rise > ONSETS_FLOOR + usual * ONSETS_OVER;
	int64_t apart = static_cast < int64_t > ( ONSETS_APART_SECONDS * ear.sample_rate );

	if ( over && !ear.above && ( ear.struck < 0 || ear.frame - ear.step - ear.struck >= apart ) ) {

		ear.struck = ear.frame - ear.step;
		ear.strikes++;

	}

	ear.above = over;
	ear.past [ ear.next ] = ear.rise;
	ear.next = ( ear.next + 1 ) % ONSETS_PAST;

}